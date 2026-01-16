#!/usr/bin/env python3
import json
import os
import time
from datetime import datetime, timezone
import threading
import queue

import requests
from web3 import Web3

MIN_GAS_PRICE_WEI = 1_000_000_000
LOG_PATH = os.path.join(os.path.dirname(__file__), "..", "results", "raw", "access_decision.jsonl")
ACTION_NAME_MAP = {
    bytes(Web3.keccak(text="READ")): "READ",
    bytes(Web3.keccak(text="WRITE")): "WRITE",
    bytes(Web3.keccak(text="EXECUTE")): "EXECUTE",
}

ACCESS_REQUEST_ABI = [
    {
        "anonymous": False,
        "inputs": [
            {"indexed": True, "internalType": "bytes32", "name": "reqId", "type": "bytes32"},
            {"indexed": True, "internalType": "bytes32", "name": "subjectUid", "type": "bytes32"},
            {"indexed": True, "internalType": "bytes32", "name": "objectUid", "type": "bytes32"},
            {"indexed": False, "internalType": "bytes32", "name": "action", "type": "bytes32"},
            {"indexed": False, "internalType": "bytes32", "name": "fogId", "type": "bytes32"},
            {"indexed": False, "internalType": "bytes32", "name": "ctxHash", "type": "bytes32"},
            {"indexed": False, "internalType": "uint256", "name": "ts", "type": "uint256"},
        ],
        "name": "AccessRequested",
        "type": "event",
    }
]

DECISION_ABI = [
    {
        "inputs": [
            {"internalType": "bytes32", "name": "reqId", "type": "bytes32"},
            {"internalType": "bool", "name": "decision", "type": "bool"},
            {"internalType": "uint256", "name": "reasonCode", "type": "uint256"},
            {"internalType": "uint256", "name": "subjectVer", "type": "uint256"},
            {"internalType": "uint256", "name": "policyVer", "type": "uint256"},
            {"internalType": "bytes32", "name": "decisionHash", "type": "bytes32"},
            {"internalType": "bytes", "name": "sigTEE", "type": "bytes"},
            {"internalType": "uint256", "name": "ts", "type": "uint256"},
        ],
        "name": "submitDecision",
        "outputs": [],
        "stateMutability": "nonpayable",
        "type": "function",
    }
]


def load_deployments():
    path = os.path.join(os.path.dirname(__file__), "..", "chain", "deploy", "deployments.json")
    with open(path, "r", encoding="utf-8") as handle:
        return json.load(handle)


def now_ts():
    return int(datetime.now(timezone.utc).timestamp() * 1000)


def mock_pdp_decision(req_id):
    decision = True
    reason_code = 0
    decision_hash = Web3.keccak(req_id)
    sig = b"mock_sig_tee"
    return decision, reason_code, decision_hash, sig


def log_jsonl(payload: dict) -> None:
    os.makedirs(os.path.dirname(LOG_PATH), exist_ok=True)
    with open(LOG_PATH, "a", encoding="utf-8") as handle:
        handle.write(json.dumps(payload) + "\n")


def main():
    rpc_url = os.environ.get("CHAIN_RPC_URL", "http://127.0.0.1:8545")
    key = os.environ.get("FOG_PRIVATE_KEY", "")
    if not key:
        raise SystemExit("FOG_PRIVATE_KEY not set")

    w3 = Web3(Web3.HTTPProvider(rpc_url))
    if not w3.is_connected():
        raise SystemExit("Cannot connect to chain RPC")

    acct = w3.eth.account.from_key(key)
    deployments = load_deployments()

    access_contract = w3.eth.contract(
        address=deployments["accessRequest"],
        abi=ACCESS_REQUEST_ABI,
    )
    decision_contract = w3.eth.contract(
        address=deployments["decision"],
        abi=DECISION_ABI,
    )

    pdp_url = os.environ.get("PDP_URL", "http://127.0.0.1:9000/evaluate")
    use_pdp = os.environ.get("FOG_USE_PDP", "0") == "1"
    nonce_lock = threading.Lock()
    next_nonce = w3.eth.get_transaction_count(acct.address, "pending")
    receipt_q = queue.Queue()

    def receipt_worker():
        while True:
            item = receipt_q.get()
            if item is None:
                break
            tx_hash, meta = item
            try:
                receipt = w3.eth.wait_for_transaction_receipt(tx_hash)
                t_tx_confirm = now_ts()
                print(f"decision tx {receipt.transactionHash.hex()} mined")
                log_jsonl(
                    {
                        "reqId": meta["reqId"],
                        "subjectUid": meta["subjectUid"],
                        "objectUid": meta["objectUid"],
                        "action": meta["action"],
                        "t_event_seen": meta["t_event_seen"],
                        "t_pdp_start": meta["t_pdp_start"],
                        "t_pdp_end": meta["t_pdp_end"],
                        "pdp_process_us": meta.get("pdp_process_us"),
                        "t_dec_tx_sent": meta["t_dec_tx_sent"],
                        "t_dec_tx_confirm": t_tx_confirm,
                        "gasUsed_decision": receipt.gasUsed,
                    }
                )
            except Exception as exc:
                print(f"decision tx receipt failed: {exc}")

    threading.Thread(target=receipt_worker, daemon=True).start()

    event_filter = access_contract.events.AccessRequested.create_filter(fromBlock="latest")
    print("fog_agent mock PDP: listening for AccessRequested events")

    while True:
        for event in event_filter.get_new_entries():
            req_id = event["args"]["reqId"]
            t_event_seen = now_ts()
            if use_pdp:
                t_pdp_start = now_ts()
                action_name = ACTION_NAME_MAP.get(bytes(event["args"]["action"]), "")
                body = {
                    "reqId": req_id.hex(),
                    "subjectUid": event["args"]["subjectUid"].hex(),
                    "objectUid": event["args"]["objectUid"].hex(),
                    "action": event["args"]["action"].hex(),
                    "actionName": action_name,
                    "env": {"timeCategory": "working_hours", "emergency_mode": False, "system_load": 10},
                }
                resp = requests.post(pdp_url, json=body, timeout=5)
                if resp.status_code != 200:
                    raise SystemExit(f"PDP error: {resp.text}")
                data = resp.json()
                decision = bool(data["decision"])
                reason_code = int(data["reasonCode"])
                decision_hash = Web3.to_bytes(hexstr=data["decisionHash"])
                sig = Web3.to_bytes(hexstr=data["sigTEE"])
                pdp_process_us = data.get("pdpProcessUs")
                t_pdp_end = now_ts()
            else:
                decision, reason_code, decision_hash, sig = mock_pdp_decision(req_id)
                pdp_process_us = None
                t_pdp_start = t_event_seen
                t_pdp_end = t_event_seen
            t_tx_sent = now_ts()
            base_gas_price = max(w3.eth.gas_price, MIN_GAS_PRICE_WEI)
            try:
                last_error = None
                for attempt in range(3):
                    with nonce_lock:
                        current_nonce = w3.eth.get_transaction_count(acct.address, "pending")
                        if current_nonce > next_nonce:
                            next_nonce = current_nonce
                        nonce = next_nonce
                        next_nonce += 1
                    gas_price = max(int(base_gas_price * (2 ** attempt)), MIN_GAS_PRICE_WEI)
                    tx = decision_contract.functions.submitDecision(
                        req_id,
                        decision,
                        reason_code,
                        1,
                        1,
                        decision_hash,
                        sig,
                        now_ts(),
                    ).build_transaction(
                        {
                            "from": acct.address,
                            "nonce": nonce,
                            "gas": 300000,
                            "gasPrice": gas_price,
                        }
                    )
                    signed = acct.sign_transaction(tx)
                    try:
                        tx_hash = w3.eth.send_raw_transaction(signed.rawTransaction)
                        receipt_q.put(
                            (
                                tx_hash,
                                {
                                    "reqId": req_id.hex(),
                                    "subjectUid": event["args"]["subjectUid"].hex(),
                                    "objectUid": event["args"]["objectUid"].hex(),
                                    "action": event["args"]["action"].hex(),
                                    "t_event_seen": t_event_seen,
                                    "t_pdp_start": t_pdp_start,
                                    "t_pdp_end": t_pdp_end,
                                    "pdp_process_us": pdp_process_us,
                                    "t_dec_tx_sent": t_tx_sent,
                                },
                            )
                        )
                        time.sleep(0.05)
                        last_error = None
                        break
                    except ValueError as exc:
                        err = exc.args[0] if exc.args else exc
                        msg = str(err.get("message", "")) if isinstance(err, dict) else str(err)
                        last_error = msg
                        if "Nonce too low" in msg or "Replacement transaction underpriced" in msg:
                            with nonce_lock:
                                next_nonce = w3.eth.get_transaction_count(acct.address, "pending")
                            time.sleep(0.2)
                            continue
                        raise
                if last_error:
                    print(f"decision tx failed after retries: {last_error}")
            except ValueError as exc:
                err = exc.args[0] if exc.args else exc
                print(f"decision tx failed: {err}")
                if isinstance(err, dict) and "Nonce too low" in str(err.get("message", "")):
                    with nonce_lock:
                        next_nonce = w3.eth.get_transaction_count(acct.address, "pending")
                        retry_nonce = next_nonce
                        next_nonce += 1
                    retry_tx = decision_contract.functions.submitDecision(
                        req_id,
                        decision,
                        reason_code,
                        1,
                        1,
                        decision_hash,
                        sig,
                        now_ts(),
                    ).build_transaction(
                        {
                            "from": acct.address,
                            "nonce": retry_nonce,
                            "gas": 300000,
                            "gasPrice": max(w3.eth.gas_price, MIN_GAS_PRICE_WEI),
                        }
                    )
                    retry_signed = acct.sign_transaction(retry_tx)
                    retry_hash = w3.eth.send_raw_transaction(retry_signed.rawTransaction)
                    receipt_q.put(
                        (
                            retry_hash,
                            {
                                "reqId": req_id.hex(),
                                "subjectUid": event["args"]["subjectUid"].hex(),
                                "objectUid": event["args"]["objectUid"].hex(),
                                "action": event["args"]["action"].hex(),
                            "t_event_seen": t_event_seen,
                            "t_pdp_start": t_pdp_start,
                            "t_pdp_end": t_pdp_end,
                            "pdp_process_us": pdp_process_us,
                            "t_dec_tx_sent": t_tx_sent,
                        },
                    )
                )

        time.sleep(2)


if __name__ == "__main__":
    main()
