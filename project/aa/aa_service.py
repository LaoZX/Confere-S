#!/usr/bin/env python3
import base64
import hashlib
import json
import os
from datetime import datetime, timedelta, timezone
from pathlib import Path

import requests
from fastapi import FastAPI, HTTPException
from nacl import public, signing
from nacl.encoding import RawEncoder
from nacl.exceptions import CryptoError
from web3 import Web3

APP = FastAPI(title="AA Service", version="0.1.0")

BASE_DIR = Path(__file__).resolve().parent
MAPPING_PATH = BASE_DIR / "mapping.json"
KEYS_PATH = BASE_DIR / "aa_keys.json"
TEE_PUB_PATH = BASE_DIR / "tee_pub.key"
MIN_GAS_PRICE_WEI = 1_000_000_000
LOG_PATH = BASE_DIR.parent / "results" / "raw" / "aa_registration.jsonl"


def now_ts() -> int:
    return int(datetime.now(timezone.utc).timestamp() * 1000)


def b64e(data: bytes) -> str:
    return base64.b64encode(data).decode("ascii")


def b64d(data: str) -> bytes:
    return base64.b64decode(data.encode("ascii"))


def sha256_hex(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def to_bytes32_hex(data: bytes) -> str:
    return "0x" + data[:32].ljust(32, b"\x00").hex()


def hash_regcred(regcred: dict) -> bytes:
    payload = json.dumps(regcred, sort_keys=True, separators=(",", ":")).encode("utf-8")
    return hashlib.sha256(payload).digest()


def load_mapping() -> dict:
    if not MAPPING_PATH.exists():
        raise RuntimeError(f"mapping.json missing at {MAPPING_PATH}")
    with MAPPING_PATH.open("r", encoding="utf-8") as handle:
        return json.load(handle)


def load_or_create_keys() -> dict:
    if KEYS_PATH.exists():
        with KEYS_PATH.open("r", encoding="utf-8") as handle:
            return json.load(handle)

    sk = signing.SigningKey.generate()
    vk = sk.verify_key
    enc_sk = public.PrivateKey.generate()
    enc_pk = enc_sk.public_key
    data = {
        "sk_ed25519": sk.encode(encoder=RawEncoder).hex(),
        "pk_ed25519": vk.encode(encoder=RawEncoder).hex(),
        "sk_curve25519": enc_sk.encode(encoder=RawEncoder).hex(),
        "pk_curve25519": enc_pk.encode(encoder=RawEncoder).hex(),
    }
    with KEYS_PATH.open("w", encoding="utf-8") as handle:
        json.dump(data, handle, indent=2)
    return data


def load_tee_pubkey() -> public.PublicKey:
    if not TEE_PUB_PATH.exists():
        raise RuntimeError(f"TEE public key missing at {TEE_PUB_PATH}")
    raw = bytes.fromhex(TEE_PUB_PATH.read_text(encoding="utf-8").strip())
    return public.PublicKey(raw)


@APP.get("/pubkey")
def get_pubkey():
    keys = load_or_create_keys()
    return {"pk_curve25519": keys["pk_curve25519"], "pk_ed25519": keys["pk_ed25519"]}


def uid_from_device(device_id: str) -> bytes:
    return hashlib.sha256(device_id.encode("utf-8")).digest()[:32]


def sign_regcred(sk_hex: str, regcred: dict) -> str:
    sk = signing.SigningKey(bytes.fromhex(sk_hex), encoder=RawEncoder)
    sig = sk.sign(hash_regcred(regcred)).signature
    return sig.hex()


def sealed_encrypt_for(pubkey: public.PublicKey, plaintext: bytes) -> bytes:
    sealed_box = public.SealedBox(pubkey)
    return sealed_box.encrypt(plaintext)


def sealed_decrypt(sk_hex: str, ciphertext: bytes) -> bytes:
    sk = public.PrivateKey(bytes.fromhex(sk_hex))
    sealed_box = public.SealedBox(sk)
    return sealed_box.decrypt(ciphertext)


def load_chain():
    rpc = os.environ.get("CHAIN_RPC_URL", "http://127.0.0.1:8545")
    priv = os.environ.get("AA_PRIVATE_KEY", "")
    if not priv:
        raise RuntimeError("AA_PRIVATE_KEY not set")
    deploy_path = BASE_DIR.parent / "chain" / "deploy" / "deployments.json"
    if not deploy_path.exists():
        raise RuntimeError(f"deployments.json missing at {deploy_path}")
    deployments = json.loads(deploy_path.read_text(encoding="utf-8"))
    w3 = Web3(Web3.HTTPProvider(rpc))
    if not w3.is_connected():
        raise RuntimeError("chain RPC not reachable")
    acct = w3.eth.account.from_key(priv)
    return w3, acct, deployments["registry"]


def log_jsonl(payload: dict) -> None:
    LOG_PATH.parent.mkdir(parents=True, exist_ok=True)
    with LOG_PATH.open("a", encoding="utf-8") as handle:
        handle.write(json.dumps(payload) + "\n")


REGISTRY_ABI = [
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


@APP.post("/register_request")
def register_request(payload: dict):
    if "msg_r1" not in payload:
        raise HTTPException(status_code=400, detail="msg_r1 missing")

    t_req_received = now_ts()
    keys = load_or_create_keys()
    try:
        decrypted = sealed_decrypt(keys["sk_curve25519"], b64d(payload["msg_r1"]))
    except CryptoError as exc:
        raise HTTPException(status_code=400, detail=f"decrypt failed: {exc}") from exc

    r1 = json.loads(decrypted.decode("utf-8"))
    device_id = r1["device_ID"]
    mapping = load_mapping()
    if device_id not in mapping:
        raise HTTPException(status_code=404, detail="device not found")

    m = mapping[device_id]
    uid_bytes = uid_from_device(device_id)
    regcred = {
        "UID": uid_bytes.hex(),
        "device_ID": device_id,
        "attrs_subject": m["attrs_subject"],
        "attrs_object": m["attrs_object"],
        "policyId": m["policyId"],
        "policyRef": m["policyRef"],
        "attrVer": 1,
        "policyVer": 1,
        "expiry": int((datetime.now(timezone.utc) + timedelta(days=30)).timestamp()),
        "ts": now_ts(),
    }
    sig_aa = sign_regcred(keys["sk_ed25519"], regcred)
    t_r2_done = now_ts()

    tee_pub = load_tee_pubkey()
    msg_r3 = sealed_encrypt_for(
        tee_pub,
        json.dumps(
            {
                "regcred": regcred,
                "sig_aa": sig_aa,
                "nonce_aa": sha256_hex(os.urandom(8)),
                "ts": now_ts(),
            },
            separators=(",", ":"),
        ).encode("utf-8"),
    )

    pdp_url = os.environ.get("AA_PDP_URL", "http://127.0.0.1:9000/register")
    allow_mock = os.environ.get("AA_ALLOW_MOCK_PDP", "1") == "1"

    attr_commit = to_bytes32_hex(hashlib.sha256(json.dumps(m["attrs_subject"]).encode("utf-8")).digest())
    policy_commit = to_bytes32_hex(hashlib.sha256(json.dumps(m["policyRef"]).encode("utf-8")).digest())
    subject_ver = 1
    policy_ver = 1
    t_r4_done = now_ts()

    if not allow_mock:
        resp = requests.post(pdp_url, json={"msg_r3": b64e(msg_r3)}, timeout=5)
        if resp.status_code != 200:
            raise HTTPException(status_code=502, detail=f"PDP register failed: {resp.text}")
        body = resp.json()
        attr_commit = body["attrCommit"]
        policy_commit = body["policyCommit"]
        subject_ver = body["subjectVer"]
        policy_ver = body["policyVer"]
        t_r4_done = now_ts()

    w3, acct, registry_addr = load_chain()
    contract = w3.eth.contract(address=registry_addr, abi=REGISTRY_ABI)

    t_tx_sent = now_ts()
    tx = contract.functions.register(
        Web3.to_bytes(hexstr="0x" + uid_bytes.hex()),
        Web3.keccak(text=m["fogId"]),
        Web3.keccak(text=m["domainId"]),
        Web3.to_bytes(hexstr=attr_commit),
        Web3.to_bytes(hexstr=policy_commit),
        subject_ver,
        policy_ver,
        now_ts(),
    ).build_transaction(
        {
            "from": acct.address,
            "nonce": w3.eth.get_transaction_count(acct.address),
            "gas": 500000,
            "gasPrice": max(w3.eth.gas_price, MIN_GAS_PRICE_WEI),
        }
    )
    signed = acct.sign_transaction(tx)
    tx_hash = w3.eth.send_raw_transaction(signed.rawTransaction)
    receipt = w3.eth.wait_for_transaction_receipt(tx_hash)
    t_tx_confirm = now_ts()

    log_jsonl(
        {
            "device_ID": device_id,
            "uid": uid_bytes.hex(),
            "t_R1_send": r1.get("ts"),
            "t_req_received": t_req_received,
            "t_R2_done": t_r2_done,
            "t_R4_seal_done": t_r4_done,
            "t_R5_tx_sent": t_tx_sent,
            "t_R5_tx_confirm": t_tx_confirm,
            "gasUsed": receipt.gasUsed,
        }
    )

    return {
        "uid": uid_bytes.hex(),
        "txHash": receipt.transactionHash.hex(),
        "attrCommit": attr_commit,
        "policyCommit": policy_commit,
        "subjectVer": subject_ver,
        "policyVer": policy_ver,
    }
