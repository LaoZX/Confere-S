# System S Instructions

This guide provides step-by-step commands to start each component, run tests, and re-run with clean state.
Target host: `ubuntu@49.232.246.86`.

## 1) Prereqs (remote)
```bash
sudo apt-get update
sudo apt-get install -y build-essential libsodium-dev
```

## 2) Start Chain + Deploy Contracts
Start QBFT:
```bash
cd ~/project/chain/scripts
./start_qbft.sh
```

Wait for RPC readiness (avoids `SocketError: other side closed`):
```bash
for i in {1..10}; do
  curl -s -H "Content-Type: application/json" \
    -d '{"jsonrpc":"2.0","method":"eth_blockNumber","params":[],"id":1}' \
    http://127.0.0.1:8545 && break
  sleep 2
done
```

Deploy contracts:
```bash
cd ~/project/chain/deploy
export DEPLOYER_PRIVATE_KEY=$(cat ~/project/chain/qbft/nodes/node0/key)
export HARDHAT_DISABLE_TELEMETRY=1
./deploy.sh
```
Parameters:
- `DEPLOYER_PRIVATE_KEY`: deployer account (node0) used to send deploy txs.
- `HARDHAT_DISABLE_TELEMETRY=1`: disable Hardhat analytics.

## 3) Start Services
Build PDP:
```bash
cd ~/project/pdp
make clean && make
```

Generate temporary TEE keypair (sealed-box for Msg_R3):
```bash
python3 - <<'PY'
from nacl import public
from nacl.encoding import RawEncoder
from pathlib import Path
key = public.PrivateKey.generate()
priv = key.encode(encoder=RawEncoder).hex()
pub = key.public_key.encode(encoder=RawEncoder).hex()
base = Path('~/project/aa').expanduser()
base.mkdir(parents=True, exist_ok=True)
(base / 'tee_priv.key').write_text(priv + '\n')
(base / 'tee_pub.key').write_text(pub + '\n')
print(pub)
PY
```

Start PDP host (fresh signing key if needed):
```bash
rm -f ~/project/pdp/sealed/tee_sign_key.bin ~/project/pdp/tee_sign_pub.hex
nohup ~/project/pdp/host/pdp_host > ~/project/pdp/host/pdp_host.log 2>&1 &
curl -s http://127.0.0.1:9000/health
```
Note: PDP loads `data/policies.json` into the enclave at startup; restart PDP after policy changes.

Start AA service (real PDP):
```bash
export AA_PRIVATE_KEY=$(cat ~/project/chain/qbft/nodes/node0/key)
export AA_ALLOW_MOCK_PDP=0
nohup python3 -m uvicorn aa_service:APP --host 0.0.0.0 --port 8000 --app-dir ~/project/aa > ~/project/aa/aa_service.log 2>&1 &
```
Parameters:
- `AA_PRIVATE_KEY`: account used by AA to submit Registry txs.
- `AA_ALLOW_MOCK_PDP=0`: use real PDP; set `1` for mock.

Start fog agent (real PDP):
```bash
export FOG_PRIVATE_KEY=$(cat ~/project/chain/qbft/nodes/node0/key)
export FOG_USE_PDP=1
export PDP_URL=http://127.0.0.1:9000/evaluate
export CHAIN_RPC_URL=http://127.0.0.1:8545
nohup python3 ~/project/fog/fog_agent.py > ~/project/fog/fog_agent.log 2>&1 &
```
Parameters:
- `FOG_PRIVATE_KEY`: account used by fog agent to submit Decision txs.
- `FOG_USE_PDP=1`: call PDP `/evaluate`; set `0` for mock PERMIT.
- `PDP_URL`: PDP endpoint.
- `CHAIN_RPC_URL`: Besu RPC endpoint.

## 4) Dataset Generation
```bash
python3 ~/project/workload/workload.py generate --N 100 --seed 42 --run-id run1
```
To limit policy IDs, add `-p`:
```bash
python3 ~/project/workload/workload.py generate --N 100 --seed 42 --run-id run1 -p 50
```
Parameters:
- `--N`: number of devices to generate.
- `--seed`: deterministic seed for repeatable attributes/policies.
- `--run-id`: suffix appended to `device_ID` (changes UID, avoids reuse).
- `-p/--policies`: limit policy IDs to `policy-1..policy-N` (must exist in `data/policies.json`).

## 5) Registration Test (AA path)
1) Clear old registration log:
```bash
rm -f ~/project/results/raw/aa_registration.jsonl
```
2) Register first N devices via AA:
```bash
python3 - <<'PY'
import json, requests, base64
from nacl import public

N = 100
base = "/home/ubuntu/project"
devices = json.load(open(f"{base}/data/devices.json"))
pk_hex = requests.get("http://127.0.0.1:8000/pubkey", timeout=5).json()["pk_curve25519"]
pk = public.PublicKey(bytes.fromhex(pk_hex))

def seal_box(msg: bytes) -> str:
    sealed = public.SealedBox(pk).encrypt(msg)
    return base64.b64encode(sealed).decode("ascii")

for d in devices[:N]:
    payload = {"device_ID": d["device_ID"], "manufacturer_meta": d["manufacturer_meta"], "nonce_D": "n1", "ts": 0}
    msg_r1 = seal_box(json.dumps(payload).encode("utf-8"))
    r = requests.post("http://127.0.0.1:8000/register_request", json={"msg_r1": msg_r1}, timeout=10)
    print(d["device_ID"], r.status_code)
PY
```
Parameters:
- `N`: number of devices to register (first N entries in `data/devices.json`).

## 6) Access Test (single pair)
1) Clear old access logs:
```bash
rm -f ~/project/results/raw/access_request.jsonl ~/project/results/raw/access_decision.jsonl
```
2) Restart fog agent (ensure it starts before requests):
```bash
pkill -f fog_agent.py || true
export FOG_PRIVATE_KEY=$(cat ~/project/chain/qbft/nodes/node0/key)
export FOG_USE_PDP=1
export PDP_URL=http://127.0.0.1:9000/evaluate
export CHAIN_RPC_URL=http://127.0.0.1:8545
nohup python3 ~/project/fog/fog_agent.py > ~/project/fog/fog_agent.log 2>&1 &
sleep 1
```
3) Send requests:
```bash
export WORKLOAD_PRIVATE_KEY=$(cat ~/project/chain/qbft/nodes/node0/key)
python3 ~/project/workload/workload.py access --subject-id device-0003-run1 --object-id device-0001-run1 --action READ --count 100 --concurrency 1
```
Parameters:
- `--subject-id`, `--object-id`: device IDs (must be registered).
- `--action`: READ/WRITE/EXECUTE.
- `--count`: total requests to send.
- `--concurrency`: number of parallel requests.

## 7) Access Test (multiple pairs)
```bash
export WORKLOAD_PRIVATE_KEY=$(cat ~/project/chain/qbft/nodes/node0/key)
python3 ~/project/workload/workload.py access --from-devices --pairs 10 --seed 42 --action READ --count 500 --concurrency 1
```
Parameters:
- `--from-devices`: choose subjects/objects from `data/devices.json`.
- `--pairs`: number of subject/object pairs to cycle.
- `--seed`: deterministic pair selection.

## 8) Generate Report
```bash
python3 ~/project/workload/summarize.py
cat ~/project/results/summary/report.md
```

## 9) Re-run With New Counts (no chain reset)
- Registration: regenerate with a new `--run-id`, clear `aa_registration.jsonl`, re-run AA registration.
- Access: clear access logs, restart fog agent, run `access --count NEW_COUNT --concurrency K`.

## 10) Clean Re-run (Full Reset)
1) Stop services:
```bash
pkill -f fog_agent.py || true
pkill -f "uvicorn aa_service:APP" || true
pkill -f pdp_host || true
```
2) Reset chain state:
```bash
cd ~/project/chain/scripts
./stop_qbft.sh
rm -rf ~/project/chain/qbft
./start_qbft.sh
```
3) Fund node0 and redeploy:
```bash
cd ~/project/chain/deploy
export ADDR=$(node -e "const {Wallet}=require('ethers'); console.log(new Wallet('$(cat ~/project/chain/qbft/nodes/node0/key)').address.toLowerCase())")
export GEN=~/project/chain/qbft/config/genesis.json
python3 - <<'PY'
import json, os
gen = os.environ["GEN"]
addr = os.environ["ADDR"]
with open(gen, "r") as f:
    data = json.load(f)
data.setdefault("alloc", {})
data["alloc"][addr] = {"balance": "0x3635C9ADC5DEA00000"}  # 1000 ETH
with open(gen, "w") as f:
    json.dump(data, f, indent=2)
print("funded", addr)
PY
for i in 0 1 2 3; do
  cp $GEN ~/project/chain/qbft/nodes/node$i/genesis.json
  rm -rf ~/project/chain/qbft/nodes/node$i/database
done
cd ~/project/chain/scripts
./stop_qbft.sh
./start_qbft.sh
cd ~/project/chain/deploy
export DEPLOYER_PRIVATE_KEY=$(cat ~/project/chain/qbft/nodes/node0/key)
export HARDHAT_DISABLE_TELEMETRY=1
./deploy.sh
```
4) Re-export keys (node0 key changes after reset):
```bash
export AA_PRIVATE_KEY=$(cat ~/project/chain/qbft/nodes/node0/key)
export FOG_PRIVATE_KEY=$(cat ~/project/chain/qbft/nodes/node0/key)
export WORKLOAD_PRIVATE_KEY=$(cat ~/project/chain/qbft/nodes/node0/key)
```
5) Clear logs:
```bash
rm -f ~/project/results/raw/aa_registration.jsonl
rm -f ~/project/results/raw/access_request.jsonl ~/project/results/raw/access_decision.jsonl
```
6) Start PDP/AA/Fog and run tests again.

## 11) Option B: Deploy Fresh Contracts Only (keep chain state)
1) Deploy new contracts:
```bash
cd ~/project/chain/deploy
export DEPLOYER_PRIVATE_KEY=$(cat ~/project/chain/qbft/nodes/node0/key)
export HARDHAT_DISABLE_TELEMETRY=1
./deploy.sh
```
2) Restart services that cache addresses:
```bash
pkill -f fog_agent.py || true
pkill -f "uvicorn aa_service:APP" || true
```
3) Re-export keys:
```bash
export AA_PRIVATE_KEY=$(cat ~/project/chain/qbft/nodes/node0/key)
export FOG_PRIVATE_KEY=$(cat ~/project/chain/qbft/nodes/node0/key)
export WORKLOAD_PRIVATE_KEY=$(cat ~/project/chain/qbft/nodes/node0/key)
```
4) Start services again:
```bash
nohup python3 -m uvicorn aa_service:APP --host 0.0.0.0 --port 8000 --app-dir ~/project/aa > ~/project/aa/aa_service.log 2>&1 &
nohup python3 ~/project/fog/fog_agent.py > ~/project/fog/fog_agent.log 2>&1 &
```

## 12) Health Checks
Chain:
```bash
cd ~/project/chain/scripts
./status_qbft.sh
```
or:
```bash
curl -s -H "Content-Type: application/json" \
  -d '{"jsonrpc":"2.0","method":"eth_blockNumber","params":[],"id":1}' \
  http://127.0.0.1:8545
```

AA service:
```bash
pgrep -af "uvicorn aa_service:APP"
curl -s http://127.0.0.1:8000/pubkey
```

Fog agent:
```bash
pgrep -af fog_agent.py
tail -n 5 ~/project/fog/fog_agent.log
```

PDP host:
```bash
curl -s http://127.0.0.1:9000/health
```

## 13) Finish (stop services)
```bash
pkill -f fog_agent.py || true
pkill -f "uvicorn aa_service:APP" || true
pkill -f pdp_host || true
cd ~/project/chain/scripts && ./stop_qbft.sh
```
