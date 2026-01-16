#!/usr/bin/env python3
import argparse
import hashlib
import json
import os
import random
import time
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor, as_completed
import threading

from web3 import Web3

BASE_DIR = Path(__file__).resolve().parent
DATA_DIR = BASE_DIR.parent / "data"
AA_DIR = BASE_DIR.parent / "aa"
MIN_GAS_PRICE_WEI = 1_000_000_000
LOG_PATH = BASE_DIR.parent / "results" / "raw" / "access_request.jsonl"
LOG_LOCK = threading.Lock()


class NonceState:
    def __init__(self, w3, address):
        self.w3 = w3
        self.address = address
        self.lock = threading.Lock()
        self.next_nonce = w3.eth.get_transaction_count(address, "pending")

    def reserve(self) -> int:
        with self.lock:
            current = self.w3.eth.get_transaction_count(self.address, "pending")
            if current > self.next_nonce:
                self.next_nonce = current
            nonce = self.next_nonce
            self.next_nonce += 1
            return nonce

SUBJECT_ROLES = ["employee", "security", "contractor"]
ORGS = ["acme", "globex"]
DEPARTMENTS = ["engineering", "security", "operations"]
OFFICES = ["HQ-1", "HQ-2"]
DEVICE_TYPES = ["badge", "computer", "sensor"]
LOCATIONS = ["L1", "L2", "L3"]

RESOURCE_TYPES = ["doorLock", "monitor_data", "hvac"]
OWNER_DEPTS = ["engineering", "security", "operations"]
SENS_LEVELS = ["low", "medium", "high"]


def deterministic_devices(count: int, seed: int, run_id: str = "", policy_count: int = 0):
    rng = random.Random(seed)
    devices = []
    mapping = {}
    for idx in range(count):
        suffix = f"-{run_id}" if run_id else ""
        device_id = f"device-{idx:04d}{suffix}"
        manufacturer_meta = {"model": f"M{rng.randint(1, 5)}", "vendor": rng.choice(ORGS)}
        subject = {
            "role": rng.choice(SUBJECT_ROLES),
            "organization": rng.choice(ORGS),
            "department": rng.choice(DEPARTMENTS),
            "office": rng.choice(OFFICES),
            "deviceType": rng.choice(DEVICE_TYPES),
            "location": rng.choice(LOCATIONS),
        }
        obj = {
            "resourceType": rng.choice(RESOURCE_TYPES),
            "ownerDept": rng.choice(OWNER_DEPTS),
            "sensitivityLevel": rng.choice(SENS_LEVELS),
            "location": rng.choice(LOCATIONS),
        }
        if subject["role"] == "employee":
            policy_id = "policy-1"
        elif subject["department"] == "security" and subject["deviceType"] == "computer":
            policy_id = "policy-2"
        elif subject["department"] == obj["ownerDept"] and obj["sensitivityLevel"] in {"low", "medium"}:
            policy_id = "policy-3"
        elif subject["role"] == "security":
            policy_id = "policy-4"
        else:
            policy_id = "policy-5"
        if policy_count and policy_count > 0:
            base_num = int(policy_id.split("-", 1)[1])
            policy_id = f"policy-{((base_num - 1) % policy_count) + 1}"
        mapping[device_id] = {
            "attrs_subject": subject,
            "attrs_object": obj,
            "policyId": policy_id,
            "policyRef": policy_id,
            "fogId": "fog-1",
            "domainId": "domain-1",
        }
        devices.append({"device_ID": device_id, "manufacturer_meta": manufacturer_meta})
    return devices, mapping


def write_json(path: Path, payload):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(payload, indent=2), encoding="utf-8")


def generate_dataset(args):
    devices, mapping = deterministic_devices(args.N, args.seed, args.run_id, args.policies)
    write_json(DATA_DIR / "devices.json", devices)
    write_json(AA_DIR / "mapping.json", mapping)
    # policies.json is static; keep if exists
    if not (DATA_DIR / "policies.json").exists():
        raise SystemExit("policies.json missing; expected to be committed")
    print(f"Wrote {len(devices)} devices and mapping with seed {args.seed}")


def uid_from_device(device_id: str) -> bytes:
    return hashlib.sha256(device_id.encode("utf-8")).digest()[:32]


def bytes32_from_hex(hexstr: str) -> bytes:
    clean = hexstr.lower()
    if clean.startswith("0x"):
        clean = clean[2:]
    if len(clean) != 64:
        raise ValueError("expected 32-byte hex value")
    return bytes.fromhex(clean)


def now_ms() -> int:
    return int(time.time() * 1000)


def _access_contract_abi():
    return [
        {
            "inputs": [
                {"internalType": "bytes32", "name": "reqId", "type": "bytes32"},
                {"internalType": "bytes32", "name": "subjectUid", "type": "bytes32"},
                {"internalType": "bytes32", "name": "objectUid", "type": "bytes32"},
                {"internalType": "bytes32", "name": "action", "type": "bytes32"},
                {"internalType": "bytes32", "name": "ctxHash", "type": "bytes32"},
                {"internalType": "uint256", "name": "ts", "type": "uint256"},
            ],
            "name": "submitRequest",
            "outputs": [],
            "stateMutability": "nonpayable",
            "type": "function",
        }
    ]


def write_access_log(entry: dict) -> None:
    LOG_PATH.parent.mkdir(parents=True, exist_ok=True)
    with LOG_LOCK:
        if not LOG_PATH.exists():
            LOG_PATH.write_text("", encoding="utf-8")
        with LOG_PATH.open("a", encoding="utf-8") as handle:
            handle.write(json.dumps(entry) + "\n")


def _send_access_request(rpc_url, private_key, contract_addr, subject_uid, object_uid, action_bytes, ctx_hash, nonce_state):
    w3 = Web3(Web3.HTTPProvider(rpc_url))
    acct = w3.eth.account.from_key(private_key)
    contract = w3.eth.contract(address=contract_addr, abi=_access_contract_abi())
    req_id = Web3.keccak(text=f"req-{time.time_ns()}")
    t_req_sent = now_ms()
    base_gas_price = max(w3.eth.gas_price, MIN_GAS_PRICE_WEI)
    last_error = None
    for attempt in range(3):
        nonce = nonce_state.reserve()
        gas_price = max(int(base_gas_price * (2 ** attempt)), MIN_GAS_PRICE_WEI)
        tx = contract.functions.submitRequest(
            req_id,
            subject_uid,
            object_uid,
            action_bytes,
            ctx_hash,
            int(time.time()),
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
            receipt = w3.eth.wait_for_transaction_receipt(tx_hash)
            t_req_confirm = now_ms()
            print(f"request tx {receipt.transactionHash.hex()} mined")
            write_access_log(
                {
                    "reqId": req_id.hex(),
                    "subjectUid": subject_uid.hex(),
                    "objectUid": object_uid.hex(),
                    "action": action_bytes.hex(),
                    "t_req_sent": t_req_sent,
                    "t_req_confirm": t_req_confirm,
                    "gasUsed_request": receipt.gasUsed,
                    "txHash": receipt.transactionHash.hex(),
                    "status": receipt.status,
                }
            )
            return
        except ValueError as exc:
            err = exc.args[0] if exc.args else exc
            msg = str(err.get("message", "")) if isinstance(err, dict) else str(err)
            last_error = msg
            if "Nonce too low" in msg or "Replacement transaction underpriced" in msg:
                time.sleep(0.5)
                continue
            raise
    print(f"request tx failed after retries: {last_error}")


def build_pairs(args):
    if args.subject_uid or args.subject_id or args.object_uid or args.object_id:
        if not args.subject_uid and not args.subject_id:
            raise SystemExit("provide --subject-uid or --subject-id")
        if not args.object_uid and not args.object_id:
            raise SystemExit("provide --object-uid or --object-id")
        subject_uid = (
            bytes32_from_hex(args.subject_uid)
            if args.subject_uid
            else uid_from_device(args.subject_id)
        )
        object_uid = (
            bytes32_from_hex(args.object_uid)
            if args.object_uid
            else uid_from_device(args.object_id)
        )
        return [(subject_uid, object_uid)]

    if not args.from_devices:
        raise SystemExit("provide subject/object or use --from-devices with --pairs")

    devices = json.loads((DATA_DIR / "devices.json").read_text(encoding="utf-8"))
    device_ids = [d["device_ID"] for d in devices]
    if len(device_ids) < 2:
        raise SystemExit("need at least 2 devices in data/devices.json")

    rng = random.Random(args.seed)
    pairs = []
    pair_count = max(int(args.pairs), 1)
    for _ in range(pair_count):
        subj = rng.choice(device_ids)
        obj = rng.choice(device_ids)
        while obj == subj:
            obj = rng.choice(device_ids)
        pairs.append((uid_from_device(subj), uid_from_device(obj)))
    return pairs


def submit_access_request(args):
    pairs = build_pairs(args)

    rpc_url = os.environ.get("CHAIN_RPC_URL", "http://127.0.0.1:8545")
    private_key = os.environ.get("WORKLOAD_PRIVATE_KEY", "")
    if not private_key:
        raise SystemExit("WORKLOAD_PRIVATE_KEY not set")

    deployments = json.loads((BASE_DIR.parent / "chain" / "deploy" / "deployments.json").read_text(encoding="utf-8"))
    contract_addr = deployments["accessRequest"]

    env = {"timeCategory": "working_hours", "emergency_mode": False, "system_load": 10}
    ctx_hash = Web3.keccak(text=json.dumps(env, separators=(",", ":")))
    action_bytes = Web3.keccak(text=args.action)

    w3 = Web3(Web3.HTTPProvider(rpc_url))
    acct = w3.eth.account.from_key(private_key)
    nonce_state = NonceState(w3, acct.address)

    count = max(int(args.count), 1)
    concurrency = max(int(args.concurrency), 1)
    if concurrency > count:
        concurrency = count

    if count == 1 and concurrency == 1:
        subject_uid, object_uid = pairs[0]
        _send_access_request(
            rpc_url,
            private_key,
            contract_addr,
            subject_uid,
            object_uid,
            action_bytes,
            ctx_hash,
            nonce_state,
        )
        return
    task_pairs = [pairs[i % len(pairs)] for i in range(count)]
    with ThreadPoolExecutor(max_workers=concurrency) as executor:
        futures = [
            executor.submit(
                _send_access_request,
                rpc_url,
                private_key,
                contract_addr,
                pair[0],
                pair[1],
                action_bytes,
                ctx_hash,
                nonce_state,
            )
            for pair in task_pairs
        ]
        for future in as_completed(futures):
            future.result()


def register_dummy(args):
    rpc_url = os.environ.get("CHAIN_RPC_URL", "http://127.0.0.1:8545")
    private_key = os.environ.get("WORKLOAD_PRIVATE_KEY", "")
    if not private_key:
        raise SystemExit("WORKLOAD_PRIVATE_KEY not set")

    uid = (
        bytes32_from_hex(args.uid)
        if args.uid
        else uid_from_device(args.device_id)
    )
    fog_id = Web3.keccak(text=args.fog_id)
    domain_id = Web3.keccak(text=args.domain_id)

    attr_commit = Web3.keccak(text=args.attr_commit)
    policy_commit = Web3.keccak(text=args.policy_commit)

    deployments = json.loads((BASE_DIR.parent / "chain" / "deploy" / "deployments.json").read_text(encoding="utf-8"))
    w3 = Web3(Web3.HTTPProvider(rpc_url))
    acct = w3.eth.account.from_key(private_key)

    registry_abi = [
        {
            "inputs": [
                {"internalType": "bytes32", "name": "uid", "type": "bytes32"},
                {"internalType": "bytes32", "name": "fogId", "type": "bytes32"},
                {"internalType": "bytes32", "name": "domainId", "type": "bytes32"},
                {"internalType": "bytes32", "name": "attrCommit", "type": "bytes32"},
                {"internalType": "bytes32", "name": "policyCommit", "type": "bytes32"},
                {"internalType": "uint256", "name": "attrVer", "type": "uint256"},
                {"internalType": "uint256", "name": "policyVer", "type": "uint256"},
                {"internalType": "uint256", "name": "ts", "type": "uint256"},
            ],
            "name": "register",
            "outputs": [],
            "stateMutability": "nonpayable",
            "type": "function",
        }
    ]

    contract = w3.eth.contract(address=deployments["registry"], abi=registry_abi)
    tx = contract.functions.register(
        uid,
        fog_id,
        domain_id,
        attr_commit,
        policy_commit,
        1,
        1,
        int(time.time()),
    ).build_transaction(
        {
            "from": acct.address,
            "nonce": w3.eth.get_transaction_count(acct.address),
            "gas": 300000,
            "gasPrice": max(w3.eth.gas_price, MIN_GAS_PRICE_WEI),
        }
    )
    signed = acct.sign_transaction(tx)
    tx_hash = w3.eth.send_raw_transaction(signed.rawTransaction)
    receipt = w3.eth.wait_for_transaction_receipt(tx_hash)
    print(f"register tx {receipt.transactionHash.hex()} mined")

def main():
    parser = argparse.ArgumentParser(description="Workload generator (Phase 2)")
    sub = parser.add_subparsers(dest="cmd", required=True)

    gen = sub.add_parser("generate", help="generate devices + mapping")
    gen.add_argument("--N", type=int, default=10)
    gen.add_argument("--seed", type=int, default=42)
    gen.add_argument("--run-id", type=str, default="", help="suffix appended to device IDs")
    gen.add_argument("-p", "--policies", type=int, default=0, help="number of policy IDs to use (policy-1..policy-N)")
    gen.set_defaults(func=generate_dataset)

    access = sub.add_parser("access", help="submit access request (Phase 1 validation)")
    access.add_argument("--subject-id", type=str, help="device_ID for subject")
    access.add_argument("--object-id", type=str, help="device_ID for object")
    access.add_argument("--subject-uid", type=str, help="subject UID hex (32 bytes)")
    access.add_argument("--object-uid", type=str, help="object UID hex (32 bytes)")
    access.add_argument("--action", type=str, default="READ", choices=["READ", "WRITE", "EXECUTE"])
    access.add_argument("--count", type=int, default=1, help="number of access requests to send")
    access.add_argument("--concurrency", type=int, default=1, help="parallel requests to send")
    access.add_argument("--from-devices", action="store_true", help="choose subject/object from data/devices.json")
    access.add_argument("--pairs", type=int, default=1, help="number of subject/object pairs to cycle")
    access.add_argument("--seed", type=int, default=42, help="random seed for pair selection")
    access.set_defaults(func=submit_access_request)

    reg = sub.add_parser("register_dummy", help="register dummy UID (Phase 1 validation)")
    reg.add_argument("--device-id", type=str, default="device-0000")
    reg.add_argument("--uid", type=str, help="UID hex (32 bytes)")
    reg.add_argument("--fog-id", type=str, default="fog-1")
    reg.add_argument("--domain-id", type=str, default="domain-1")
    reg.add_argument("--attr-commit", type=str, default="attrs")
    reg.add_argument("--policy-commit", type=str, default="policy")
    reg.set_defaults(func=register_dummy)

    args = parser.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
