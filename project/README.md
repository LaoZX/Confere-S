# S Prototype (System S Only)

This repo contains the proposed system S implementation:
- Permissioned EVM chain (Besu QBFT, 4 validators)
- Solidity contracts (Registry, AccessRequest, Decision)
- AA registration service
- SGX PDP host + enclave
- Fog agent (event listener + decision submit)
- Workload generator and summarizer

Target host for running the system: `ubuntu@49.232.246.86` (Ubuntu 20.04, SGX SDK at `/opt/intel/sgxsdk`).

## Prereqs (remote)
- Docker
- Node.js 18+ (Hardhat; Node 20 recommended)
- Python 3.8+
- SGX SDK installed at `/opt/intel/sgxsdk`
- Build deps: `build-essential`, `libsodium-dev`

Install deps:
```bash
sudo apt-get update
sudo apt-get install -y build-essential libsodium-dev
```

## Chain + Contracts
Start QBFT:
```bash
cd ~/project/chain/scripts
./start_qbft.sh
```
Purpose: boot the local 4-validator QBFT network and expose RPC at `127.0.0.1:8545`.

Deploy contracts:
```bash
cd ~/project/chain/deploy
export DEPLOYER_PRIVATE_KEY=$(cat ~/project/chain/qbft/nodes/node0/key)
export HARDHAT_DISABLE_TELEMETRY=1
./deploy.sh
```
Purpose: deploy Registry/AccessRequest/Decision contracts and write `chain/deploy/deployments.json`.
Parameters:
- `DEPLOYER_PRIVATE_KEY`: deployer account (node0) used to send deploy txs.
- `HARDHAT_DISABLE_TELEMETRY=1`: disable Hardhat analytics.

## Services (AA + PDP + Fog)
### Quick Start
Use the helper scripts to start services, register devices, and run access tests:
```bash
~/project/scripts/Services -start
~/project/scripts/Registration -N 10 -p 10 -run-id run1 -seed 42
~/project/scripts/Access -pair 10 -count 100 -concurrency 1
```
Notes:
- `Services` starts/stops chain + contracts + PDP/AA/Fog and prints health checks.
- `Registration` generates dataset, clears old registration logs, then registers first N devices via AA.
- `Access` clears access logs and sends multi-pair access requests (no fog restart).

Quick start/stop helper:
```bash
~/project/scripts/Services -start
~/project/scripts/Services -end
```
Build PDP:
```bash
cd ~/project/pdp
make clean && make
```
Purpose: build SGX enclave and host binary.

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

Start PDP host:
```bash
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

## Dataset Generation
Generate deterministic devices + AA mapping:
```bash
python3 ~/project/workload/workload.py generate --N 100 --seed 42 --run-id run1
```
Or use the helper script for dataset generation + AA registration:
```bash
~/project/scripts/Registration -N 100 -p 10 -run-id run1 -seed 42
```
Tip: `--run-id` appends a suffix to device IDs to avoid UID reuse.
Parameters:
- `--N`: number of devices to generate.
- `--seed`: deterministic seed for repeatable attributes/policies.
- `--run-id`: suffix appended to `device_ID` (changes UID).
- `-p/--policies`: limit policy IDs to `policy-1..policy-N` (must exist in `data/policies.json`).

## Step-by-step Tests (clean runs)
Always start the fog agent before access requests.

### Registration test (AA path)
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

### Access test (single pair)
1) Clear old access logs:
```bash
rm -f ~/project/results/raw/access_request.jsonl ~/project/results/raw/access_decision.jsonl
```
2) Restart fog agent:
```bash
pkill -f fog_agent.py || true
export FOG_PRIVATE_KEY=$(cat ~/project/chain/qbft/nodes/node0/key)
export FOG_USE_PDP=1
export PDP_URL=http://127.0.0.1:9000/evaluate
export CHAIN_RPC_URL=http://127.0.0.1:8545
nohup python3 ~/project/fog/fog_agent.py > ~/project/fog/fog_agent.log 2>&1 &
sleep 1
```
3) Send requests (one subject -> one object):
```bash
export WORKLOAD_PRIVATE_KEY=$(cat ~/project/chain/qbft/nodes/node0/key)
python3 ~/project/workload/workload.py access --subject-id device-0003-run1 --object-id device-0001-run1 --action READ --count 100 --concurrency 1
```
Parameters:
- `--subject-id`, `--object-id`: device IDs (must be registered).
- `--action`: READ/WRITE/EXECUTE.
- `--count`: total requests to send.
- `--concurrency`: number of parallel requests.

### Access test (multiple pairs)
1) Clear logs and restart fog agent (same as above).
2) Send requests across multiple pairs:
```bash
export WORKLOAD_PRIVATE_KEY=$(cat ~/project/chain/qbft/nodes/node0/key)
python3 ~/project/workload/workload.py access --from-devices --pairs 10 --seed 42 --action READ --count 100 --concurrency 1
```
Parameters:
- `--from-devices`: choose subjects/objects from `data/devices.json`.
- `--pairs`: number of subject/object pairs to cycle. for unique subject/object pairs the maximum is N * (N - 1).
- `--seed`: deterministic pair selection.

### Generate report
```bash
python3 ~/project/workload/summarize.py
cat ~/project/results/summary/report.md
```

## Re-run with new counts
- Registration: regenerate with a new `--run-id`, clear `aa_registration.jsonl`, and re-run AA registration.
- Access: clear access logs, restart fog agent, then run `access --count NEW_COUNT --concurrency K`.

## Reset chain / fresh contracts
Restart chain (fresh state):
```bash
cd ~/project/chain/scripts
./stop_qbft.sh
rm -rf ~/project/chain/qbft
./start_qbft.sh
```

Deploy fresh contracts:
```bash
cd ~/project/chain/deploy
export DEPLOYER_PRIVATE_KEY=$(cat ~/project/chain/qbft/nodes/node0/key)
export HARDHAT_DISABLE_TELEMETRY=1
./deploy.sh
```

Re-export keys after a chain reset (node0 key changes):
```bash
export AA_PRIVATE_KEY=$(cat ~/project/chain/qbft/nodes/node0/key)
export FOG_PRIVATE_KEY=$(cat ~/project/chain/qbft/nodes/node0/key)
export WORKLOAD_PRIVATE_KEY=$(cat ~/project/chain/qbft/nodes/node0/key)
```

## Option B: Deploy fresh contracts only (keep chain state)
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

## Logs and Metrics
Logs in `~/project/results/raw/`:
- `aa_registration.jsonl`
- `access_request.jsonl`
- `access_decision.jsonl`

CSV + report in `~/project/results/summary/`.

## Health checks
Chain (QBFT):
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

## Finish (stop services)
```bash
pkill -f fog_agent.py || true
pkill -f "uvicorn aa_service:APP" || true
pkill -f pdp_host || true
cd ~/project/chain/scripts && ./stop_qbft.sh
```

### Report field meanings
Environment:
- `os`: host OS/kernel string.
- `python`: Python runtime version.
- `cpu`: CPU model name.
- `sgx_sdk`: SGX SDK version string (blank if not found).
- `chain_rpc`: RPC endpoint used for metrics.
- `chain_id`: chain ID (1337).
- `block_period_s`: QBFT block period from `chain/scripts/qbft-config.json`.
- `registry_addr`, `access_request_addr`, `decision_addr`: deployed contract addresses.

Registration:
- `count`: number of AA registrations logged.
- `e2e_p50_ms`: median end-to-end latency (ms) from `t_R1_send` to `t_R5_tx_confirm`.
- `e2e_p95_ms`: 95th percentile end-to-end latency (ms).
- `chain_p50_ms`: median chain confirmation time (ms) (`t_R5_tx_confirm - t_R5_tx_sent`).
- `chain_p95_ms`: 95th percentile chain confirmation time (ms).
- `throughput_rps`: registrations per second across the measurement window.
- `avg_gas`: average gas used by registration txs.
Note: if `t_R1_send` is 0/missing, the summarizer uses `t_req_received` as the start timestamp.
Note: `avg_gas` depends on chain state. Fresh UIDs cost more gas than re-registering existing UIDs.

Access:
- `count`: number of access requests logged.
- `decisions`: number of decision txs logged.
- `e2e_p50_ms`: median end-to-end latency (ms) from `t_req_sent` to `t_dec_tx_confirm`.
- `e2e_p95_ms`: 95th percentile end-to-end latency (ms).
- `pdp_p50_ms`: median PDP evaluation time (ms) (`pdpProcessMs` from enclave, fallback to `t_pdp_end - t_pdp_start`).
- `pdp_p95_ms`: 95th percentile PDP evaluation time (ms).
- `throughput_rps`: access requests per second across the request confirm window (`min(t_req_sent)` to `max(t_req_confirm)`).
- `decision_throughput_rps`: decision txs per second across the decision confirm window (`min(t_req_sent)` to `max(t_dec_tx_confirm)`).
- `avg_gas_request`: average gas used by `AccessRequest.submitRequest`.
- `avg_gas_decision`: average gas used by `Decision.submitDecision`.

Total Time:
- `registration_total_ms`, `registration_total_s`: total registration window (`min(t_R1_send|t_req_received)` to `max(t_R5_tx_confirm)`).
- `access_total_ms`, `access_total_s`: total access window (`min(t_req_sent)` to `max(t_dec_tx_confirm)`; fallback to `t_req_confirm` if no decisions).

## Notes
- `deployments.json` is overwritten by `deploy.sh`. Re-run deploy after syncing files.
- Fog agent uses mock PDP unless `FOG_USE_PDP=1`.
- AA uses mock PDP unless `AA_ALLOW_MOCK_PDP=0`.
- Summarizer normalizes timestamps: 10-digit epochs are treated as seconds and converted to ms.
