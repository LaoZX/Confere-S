#!/usr/bin/env bash
set -euo pipefail

ROOT="${HOME}/project"
CHAIN_SCRIPTS="${ROOT}/chain/scripts"
DEPLOY_DIR="${ROOT}/chain/deploy"
RESULTS_DIR="${ROOT}/results"
RAW_DIR="${RESULTS_DIR}/raw"
SUMMARY_DIR="${RESULTS_DIR}/summary"
SCALE_SUMMARY_DIR="${SUMMARY_DIR}/scale"
SCALE_RAW_DIR="${RAW_DIR}/scale"
INSTRUCTION_SEED=42
PAIRS=10
CONCURRENCY=1
CHAIN_RESET_METHOD="A_restart_chain"
DEPLOYMENTS_PATH="${DEPLOY_DIR}/deployments.json"

mkdir -p "${SCALE_SUMMARY_DIR}" "${SCALE_RAW_DIR}"
echo "# Scale Sweep (System S)" > "${SUMMARY_DIR}/Result.md"

function log_error() {
  local test_dir="$1"
  local msg="$2"
  mkdir -p "${test_dir}"
  echo "${msg}" > "${test_dir}/ERROR.txt"
}

function wait_for_rpc() {
  for _ in {1..15}; do
    if curl -s -H "Content-Type: application/json" \
      -d '{"jsonrpc":"2.0","method":"eth_blockNumber","params":[],"id":1}' \
      http://127.0.0.1:8545 >/dev/null; then
      return 0
    fi
    sleep 2
  done
  return 1
}

function wait_for_decisions() {
  local target="$1"
  local timeout_s="$2"
  local start
  start=$(date +%s)
  while true; do
    if [ -f "${RAW_DIR}/access_decision.jsonl" ]; then
      local count
      count=$(wc -l < "${RAW_DIR}/access_decision.jsonl" | tr -d ' ')
      if [ "${count}" -ge "${target}" ]; then
        return 0
      fi
    fi
    if [ $(( $(date +%s) - start )) -ge "${timeout_s}" ]; then
      return 1
    fi
    sleep 2
  done
}

function restart_chain_and_deploy() {
  pkill -f fog_agent.py || true
  pkill -f "uvicorn aa_service:APP" || true
  pkill -f pdp_host || true

  cd "${CHAIN_SCRIPTS}"
  ./stop_qbft.sh || true
  rm -rf "${ROOT}/chain/qbft"
  ./start_qbft.sh
  wait_for_rpc

  cd "${DEPLOY_DIR}"
  export ADDR0
  export ADDR1
  ADDR0=$(node -e "const {Wallet}=require('ethers'); console.log(new Wallet('$(cat ${ROOT}/chain/qbft/nodes/node0/key)').address.toLowerCase())")
  ADDR1=$(node -e "const {Wallet}=require('ethers'); console.log(new Wallet('$(cat ${ROOT}/chain/qbft/nodes/node1/key)').address.toLowerCase())")
  export GEN="${ROOT}/chain/qbft/config/genesis.json"
  python3 - <<'PY'
import json, os
gen = os.environ["GEN"]
addr0 = os.environ["ADDR0"]
addr1 = os.environ["ADDR1"]
with open(gen, "r") as f:
    data = json.load(f)
data.setdefault("alloc", {})
data["alloc"][addr0] = {"balance": "0x3635C9ADC5DEA00000"}
data["alloc"][addr1] = {"balance": "0x3635C9ADC5DEA00000"}
with open(gen, "w") as f:
    json.dump(data, f, indent=2)
print("funded", addr0, addr1)
PY
  for node_idx in 0 1 2 3; do
    cp "${GEN}" "${ROOT}/chain/qbft/nodes/node${node_idx}/genesis.json"
    rm -rf "${ROOT}/chain/qbft/nodes/node${node_idx}/database"
  done
  cd "${CHAIN_SCRIPTS}"
  ./stop_qbft.sh
  ./start_qbft.sh
  wait_for_rpc

  cd "${DEPLOY_DIR}"
  export DEPLOYER_PRIVATE_KEY
  DEPLOYER_PRIVATE_KEY="$(cat "${ROOT}/chain/qbft/nodes/node0/key")"
  export HARDHAT_DISABLE_TELEMETRY=1
  ./deploy.sh
}

function restart_services() {
  pkill -f fog_agent.py || true
  pkill -f "uvicorn aa_service:APP" || true
  pkill -f pdp_host || true

  rm -f "${ROOT}/pdp/sealed/tee_sign_key.bin" "${ROOT}/pdp/tee_sign_pub.hex"
  nohup "${ROOT}/pdp/host/pdp_host" > "${ROOT}/pdp/host/pdp_host.log" 2>&1 &
  sleep 1

  export AA_PRIVATE_KEY
  AA_PRIVATE_KEY="$(cat "${ROOT}/chain/qbft/nodes/node0/key")"
  export AA_ALLOW_MOCK_PDP=0
  nohup python3 -m uvicorn aa_service:APP --host 0.0.0.0 --port 8000 --app-dir "${ROOT}/aa" > "${ROOT}/aa/aa_service.log" 2>&1 &

  export FOG_PRIVATE_KEY
  FOG_PRIVATE_KEY="$(cat "${ROOT}/chain/qbft/nodes/node1/key")"
  export FOG_USE_PDP=1
  export PDP_URL="http://127.0.0.1:9000/evaluate"
  export CHAIN_RPC_URL="http://127.0.0.1:8545"
  nohup python3 "${ROOT}/fog/fog_agent.py" > "${ROOT}/fog/fog_agent.log" 2>&1 &
  sleep 1
}

function preflight_checks() {
  curl -s -H "Content-Type: application/json" \
    -d '{"jsonrpc":"2.0","method":"eth_blockNumber","params":[],"id":1}' \
    http://127.0.0.1:8545 >/dev/null
  curl -s http://127.0.0.1:8000/pubkey >/dev/null
  curl -s http://127.0.0.1:9000/health >/dev/null
}

function append_result() {
  local test_index="$1"
  local n="$2"
  local m="$3"
  {
    echo "## Test $(printf "%02d" "${test_index}") (N=${n}, M=${m}, concurrency=${CONCURRENCY}, pairs=${PAIRS}, seed=${INSTRUCTION_SEED})"
    cat "${SUMMARY_DIR}/report.md"
    echo "---"
  } >> "${SUMMARY_DIR}/Result.md"
}

function run_cmd() {
  set +e
  "$@"
  local code=$?
  set -e
  return "${code}"
}

function write_meta() {
  local path="$1"
  local idx="$2"
  local n="$3"
  local m="$4"
  python3 - <<PY
import json, time
data = {
  "test_index": ${idx},
  "N": ${n},
  "M": ${m},
  "concurrency": ${CONCURRENCY},
  "pairs": ${PAIRS},
  "seed": ${INSTRUCTION_SEED},
  "timestamp_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
  "chain_reset_method": "${CHAIN_RESET_METHOD}",
  "deployments_path": "${DEPLOYMENTS_PATH}",
  "notes": ""
}
with open("${path}", "w") as f:
    json.dump(data, f, indent=2)
PY
}

function archive_outputs() {
  local n="$1"
  local m="$2"
  local summary_dir="${SCALE_SUMMARY_DIR}/N${n}_M${m}"
  local raw_dir="${SCALE_RAW_DIR}/N${n}_M${m}"
  mkdir -p "${summary_dir}" "${raw_dir}"

  [ -f "${SUMMARY_DIR}/report.md" ] && cp "${SUMMARY_DIR}/report.md" "${summary_dir}/report.md"
  [ -f "${SUMMARY_DIR}/registration.csv" ] && cp "${SUMMARY_DIR}/registration.csv" "${summary_dir}/registration.csv"
  [ -f "${SUMMARY_DIR}/access.csv" ] && cp "${SUMMARY_DIR}/access.csv" "${summary_dir}/access.csv"

  [ -f "${RAW_DIR}/aa_registration.jsonl" ] && cp "${RAW_DIR}/aa_registration.jsonl" "${raw_dir}/aa_registration.jsonl"
  [ -f "${RAW_DIR}/access_request.jsonl" ] && cp "${RAW_DIR}/access_request.jsonl" "${raw_dir}/access_request.jsonl"
  [ -f "${RAW_DIR}/access_decision.jsonl" ] && cp "${RAW_DIR}/access_decision.jsonl" "${raw_dir}/access_decision.jsonl"
}

function write_scale_readme() {
  cat > "${SCALE_SUMMARY_DIR}/README.md" <<'MD'
# Scale Sweep Procedure

Each test uses:
- seed=42, pairs=10, concurrency=1
- M = 5 * N

Chain reset method: A_restart_chain.
For each test: reset chain, redeploy, restart services, register N, run access M, wait for decisions, summarize, archive.
MD
}

function aggregate_csv() {
  python3 - <<'PY'
import csv
import glob
from pathlib import Path

def json_load(path):
    import json
    return json.loads(path.read_text(encoding="utf-8"))

def parse_report(text):
    reg = {}
    access = {}
    section = None
    for line in text.splitlines():
        line = line.strip()
        if line.startswith("## "):
            if "Registration" in line:
                section = "reg"
            elif "Access" in line:
                section = "access"
            else:
                section = None
            continue
        if not line.startswith("- ") or ":" not in line:
            continue
        key, val = line[2:].split(":", 1)
        key = key.strip()
        val = val.strip()
        if section == "reg":
            reg[key] = val
        elif section == "access":
            access[key] = val
    out = {}
    out["reg_e2e_p50_ms"] = reg.get("e2e_p50_ms", "")
    out["reg_e2e_p95_ms"] = reg.get("e2e_p95_ms", "")
    out["reg_avg_gas"] = reg.get("avg_gas", "")
    out["access_e2e_p50_ms"] = access.get("e2e_p50_ms", "")
    out["access_e2e_p95_ms"] = access.get("e2e_p95_ms", "")
    out["access_pdp_p50_ms"] = access.get("pdp_p50_ms", "")
    out["access_pdp_p95_ms"] = access.get("pdp_p95_ms", "")
    out["req_throughput_rps"] = access.get("throughput_rps", "")
    out["decision_throughput_rps"] = access.get("decision_throughput_rps", "")
    out["decisions"] = access.get("decisions", "")
    if access.get("count") and access.get("decisions"):
        try:
            out["completion_ratio"] = round(float(access["decisions"]) / float(access["count"]), 3)
        except Exception:
            out["completion_ratio"] = ""
    else:
        out["completion_ratio"] = ""
    out["avg_gas_request"] = access.get("avg_gas_request", "")
    out["avg_gas_decision"] = access.get("avg_gas_decision", "")
    return out

base = Path("/home/ubuntu/project/results/summary/scale")
rows = []
for meta_path in sorted(base.glob("N*_M*/meta.json")):
    test_dir = meta_path.parent
    meta = json_load(meta_path)
    report = (test_dir / "report.md").read_text(encoding="utf-8") if (test_dir / "report.md").exists() else ""
    parsed = parse_report(report)
    rows.append({
        "N": meta.get("N", ""),
        "M": meta.get("M", ""),
        "reg_e2e_p50_ms": parsed.get("reg_e2e_p50_ms", ""),
        "reg_e2e_p95_ms": parsed.get("reg_e2e_p95_ms", ""),
        "reg_avg_gas": parsed.get("reg_avg_gas", ""),
        "access_e2e_p50_ms": parsed.get("access_e2e_p50_ms", ""),
        "access_e2e_p95_ms": parsed.get("access_e2e_p95_ms", ""),
        "access_pdp_p50_ms": parsed.get("access_pdp_p50_ms", ""),
        "access_pdp_p95_ms": parsed.get("access_pdp_p95_ms", ""),
        "req_throughput_rps": parsed.get("req_throughput_rps", ""),
        "decision_throughput_rps": parsed.get("decision_throughput_rps", ""),
        "completed": parsed.get("decisions", ""),
        "completion_ratio": parsed.get("completion_ratio", ""),
        "avg_gas_request": parsed.get("avg_gas_request", ""),
        "avg_gas_decision": parsed.get("avg_gas_decision", ""),
    })

out_path = base / "aggregate.csv"
with out_path.open("w", newline="", encoding="utf-8") as f:
    writer = csv.DictWriter(f, fieldnames=list(rows[0].keys()) if rows else [])
    if rows:
        writer.writeheader()
        writer.writerows(rows)
PY
}

write_scale_readme

for i in $(seq 1 10); do
  N=$((10 * i))
  M=$((5 * N))
  SUMMARY_DIR_TEST="${SCALE_SUMMARY_DIR}/N${N}_M${M}"
  RAW_DIR_TEST="${SCALE_RAW_DIR}/N${N}_M${M}"
  mkdir -p "${SUMMARY_DIR_TEST}" "${RAW_DIR_TEST}"

  if ! restart_chain_and_deploy; then
    log_error "${SUMMARY_DIR_TEST}" "Chain reset or deploy failed"
    continue
  fi

  restart_services
  if ! preflight_checks; then
    log_error "${SUMMARY_DIR_TEST}" "Preflight checks failed"
    continue
  fi

  python3 "${ROOT}/workload/workload.py" generate --N "${N}" --seed "${INSTRUCTION_SEED}" --run-id "run${i}"

  rm -f "${RAW_DIR}/aa_registration.jsonl" \
        "${RAW_DIR}/access_request.jsonl" \
        "${RAW_DIR}/access_decision.jsonl"
  rm -f "${SUMMARY_DIR}/report.md" \
        "${SUMMARY_DIR}/registration.csv" \
        "${SUMMARY_DIR}/access.csv"

  if ! run_cmd python3 - <<PY > "${SUMMARY_DIR_TEST}/aa_register.log" 2>&1
import json, requests, base64
from nacl import public

N = ${N}
base = "${ROOT}"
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
    if r.status_code != 200:
        raise SystemExit(f"AA register failed: {r.status_code} {r.text[:200]}")
PY
  then
    log_error "${SUMMARY_DIR_TEST}" "AA registration failed (see aa_register.log)"
    write_meta "${SUMMARY_DIR_TEST}/meta.json" "${i}" "${N}" "${M}"
    archive_outputs "${N}" "${M}"
    continue
  fi

  export WORKLOAD_PRIVATE_KEY
  WORKLOAD_PRIVATE_KEY="$(cat "${ROOT}/chain/qbft/nodes/node0/key")"
  if ! run_cmd python3 "${ROOT}/workload/workload.py" access --from-devices --pairs "${PAIRS}" --seed "${INSTRUCTION_SEED}" --action READ --count "${M}" --concurrency "${CONCURRENCY}" > "${SUMMARY_DIR_TEST}/access_run.log" 2>&1; then
    log_error "${SUMMARY_DIR_TEST}" "Access workload failed (see access_run.log)"
    write_meta "${SUMMARY_DIR_TEST}/meta.json" "${i}" "${N}" "${M}"
    archive_outputs "${N}" "${M}"
    continue
  fi

  timeout_s=$((120 + M))
  if ! wait_for_decisions "${M}" "${timeout_s}"; then
    log_error "${SUMMARY_DIR_TEST}" "Timeout waiting for decisions after ${timeout_s}s"
  fi

  if ! run_cmd python3 "${ROOT}/workload/summarize.py"; then
    log_error "${SUMMARY_DIR_TEST}" "Summarize failed"
    write_meta "${SUMMARY_DIR_TEST}/meta.json" "${i}" "${N}" "${M}"
    archive_outputs "${N}" "${M}"
    continue
  fi
  write_meta "${SUMMARY_DIR_TEST}/meta.json" "${i}" "${N}" "${M}"
  archive_outputs "${N}" "${M}"
  append_result "${i}" "${N}" "${M}"
done

aggregate_csv
