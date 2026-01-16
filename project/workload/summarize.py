#!/usr/bin/env python3
import json
from pathlib import Path
from statistics import mean
import platform

BASE_DIR = Path(__file__).resolve().parent
RAW_DIR = BASE_DIR.parent / "results" / "raw"
SUMMARY_DIR = BASE_DIR.parent / "results" / "summary"
RUN_META_PATH = SUMMARY_DIR / "run_meta.json"


def read_jsonl(path: Path):
    if not path.exists():
        return []
    rows = []
    with path.open("r", encoding="utf-8") as handle:
        for line in handle:
            line = line.strip()
            if not line:
                continue
            rows.append(json.loads(line))
    return rows


def norm_hex(value: str) -> str:
    if not isinstance(value, str):
        return ""
    v = value.lower()
    return v[2:] if v.startswith("0x") else v


def percentile(values, p):
    if not values:
        return 0
    values = sorted(values)
    k = int(round((len(values) - 1) * p))
    return values[k]


def normalize_ms(ts) -> int:
    if ts is None:
        return 0
    try:
        val = int(ts)
    except (TypeError, ValueError):
        return 0
    # Treat 10-digit epoch seconds as seconds; 13-digit epoch ms as ms.
    return val * 1000 if val < 100_000_000_000 else val


def write_csv(path: Path, headers, row):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", encoding="utf-8") as handle:
        handle.write(",".join(headers) + "\n")
        handle.write(",".join(str(row[h]) for h in headers) + "\n")


def summarize_registration():
    rows = read_jsonl(RAW_DIR / "aa_registration.jsonl")
    if not rows:
        return None
    def start_ts(row):
        r1 = normalize_ms(row.get("t_R1_send"))
        if r1 > 0:
            return r1
        return normalize_ms(row.get("t_req_received"))

    e2e = [
        normalize_ms(r["t_R5_tx_confirm"]) - start_ts(r)
        for r in rows
        if start_ts(r) > 0
    ]
    chain = [
        normalize_ms(r["t_R5_tx_confirm"]) - normalize_ms(r["t_R5_tx_sent"])
        for r in rows
    ]
    device_to_aa = []
    aa_processing = []
    aa_to_pdp = []
    aa_to_chain = []
    gas = [r["gasUsed"] for r in rows]
    total_gas = sum(gas) if gas else 0
    total_device_to_aa = 0
    total_aa_processing = 0
    total_aa_to_pdp = 0
    total_aa_to_chain = 0
    for r in rows:
        r1 = normalize_ms(r.get("t_R1_send"))
        req_received = normalize_ms(r.get("t_req_received"))
        r2_done = normalize_ms(r.get("t_R2_done"))
        r4_done = normalize_ms(r.get("t_R4_seal_done"))
        r5_sent = normalize_ms(r.get("t_R5_tx_sent"))
        r5_confirm = normalize_ms(r.get("t_R5_tx_confirm"))
        if r1 > 0 and req_received > 0:
            dt = req_received - r1
            if dt >= 0:
                device_to_aa.append(dt)
                total_device_to_aa += dt
        if req_received > 0 and r2_done > 0:
            dt = r2_done - req_received
            if dt >= 0:
                aa_processing.append(dt)
                total_aa_processing += dt
        if r2_done > 0 and r4_done > 0:
            dt = r4_done - r2_done
            if dt >= 0:
                aa_to_pdp.append(dt)
                total_aa_to_pdp += dt
        if r5_sent > 0 and r5_confirm > 0:
            dt = r5_confirm - r5_sent
            if dt >= 0:
                aa_to_chain.append(dt)
                total_aa_to_chain += dt
    starts = [start_ts(r) for r in rows if start_ts(r) > 0]
    duration_ms = max(normalize_ms(r["t_R5_tx_confirm"]) for r in rows) - min(starts)
    duration_s = duration_ms / 1000 if duration_ms > 0 else 0
    throughput = len(rows) / duration_s if duration_s > 0 else 0
    return {
        "count": len(rows),
        "e2e_p50_ms": percentile(e2e, 0.5),
        "e2e_p95_ms": percentile(e2e, 0.95),
        "chain_p50_ms": percentile(chain, 0.5),
        "chain_p95_ms": percentile(chain, 0.95),
        "device_to_aa_p50_ms": percentile(device_to_aa, 0.5),
        "device_to_aa_p95_ms": percentile(device_to_aa, 0.95),
        "aa_processing_p50_ms": percentile(aa_processing, 0.5),
        "aa_processing_p95_ms": percentile(aa_processing, 0.95),
        "aa_to_pdp_p50_ms": percentile(aa_to_pdp, 0.5),
        "aa_to_pdp_p95_ms": percentile(aa_to_pdp, 0.95),
        "aa_to_chain_p50_ms": percentile(aa_to_chain, 0.5),
        "aa_to_chain_p95_ms": percentile(aa_to_chain, 0.95),
        "throughput_rps": round(throughput, 3),
        "avg_gas": int(mean(gas)) if gas else 0,
        "total_gas_registration": int(total_gas),
        "total_device_to_aa_ms": int(total_device_to_aa),
        "total_aa_processing_ms": int(total_aa_processing),
        "total_aa_to_pdp_ms": int(total_aa_to_pdp),
        "total_aa_to_chain_ms": int(total_aa_to_chain),
    }


def summarize_access():
    req_rows = read_jsonl(RAW_DIR / "access_request.jsonl")
    dec_rows = read_jsonl(RAW_DIR / "access_decision.jsonl")
    if not req_rows:
        return None
    req_map = {norm_hex(r["reqId"]): r for r in req_rows}
    e2e = []
    pdp_process_us = []
    pdp_e2e = []
    pdp_e2e_total = 0
    pdp_process_total_us = 0
    accreq = []
    dec_tx = []
    total_accreq = 0
    total_pdp = 0
    total_dec_tx = 0
    gas_req = []
    gas_dec = []
    for d in dec_rows:
        req = req_map.get(norm_hex(d["reqId"]))
        if not req:
            continue
        e2e.append(normalize_ms(d["t_dec_tx_confirm"]) - normalize_ms(req["t_req_sent"]))
        pdp_us = d.get("pdp_process_us")
        if pdp_us is None and d.get("pdp_process_ms") is not None:
            try:
                pdp_us = int(d.get("pdp_process_ms")) * 1000
            except (TypeError, ValueError):
                pdp_us = None
        if pdp_us is not None:
            try:
                pdp_us = int(pdp_us)
                pdp_process_us.append(pdp_us)
                pdp_process_total_us += pdp_us
            except (TypeError, ValueError):
                pass
        pdp_e2e_ms = normalize_ms(d["t_pdp_end"]) - normalize_ms(d["t_pdp_start"])
        pdp_e2e.append(pdp_e2e_ms)
        if pdp_e2e_ms > 0:
            pdp_e2e_total += pdp_e2e_ms
            total_pdp += pdp_e2e_ms
        gas_dec.append(d.get("gasUsed_decision", 0))
        gas_req.append(req.get("gasUsed_request", 0))
        req_sent = normalize_ms(req.get("t_req_sent"))
        req_confirm = normalize_ms(req.get("t_req_confirm"))
        if req_sent > 0 and req_confirm > 0:
            dt = req_confirm - req_sent
            if dt >= 0:
                accreq.append(dt)
                total_accreq += dt
        dec_sent = normalize_ms(d.get("t_dec_tx_sent"))
        dec_confirm = normalize_ms(d.get("t_dec_tx_confirm"))
        if dec_sent > 0 and dec_confirm > 0:
            dt = dec_confirm - dec_sent
            if dt >= 0:
                dec_tx.append(dt)
                total_dec_tx += dt
    sent_times = [normalize_ms(req.get("t_req_sent")) for req in req_rows if req.get("t_req_sent")]
    confirm_times = [normalize_ms(req.get("t_req_confirm")) for req in req_rows if req.get("t_req_confirm")]
    if sent_times and confirm_times:
        duration_ms = max(confirm_times) - min(sent_times)
        duration_s = duration_ms / 1000 if duration_ms > 0 else 0
        throughput = len(confirm_times) / duration_s if duration_s > 0 else 0
    else:
        throughput = 0
    dec_times = [normalize_ms(d["t_dec_tx_confirm"]) for d in dec_rows if d.get("t_dec_tx_confirm")]
    if sent_times and dec_times:
        dec_duration_ms = max(dec_times) - min(sent_times)
        dec_duration_s = dec_duration_ms / 1000 if dec_duration_ms > 0 else 0
        decision_throughput = len(dec_times) / dec_duration_s if dec_duration_s > 0 else 0
    else:
        decision_throughput = 0
    total_gas_request = int(sum(gas_req)) if gas_req else 0
    total_gas_decision = int(sum(gas_dec)) if gas_dec else 0
    avg_gas_request = int(mean(gas_req)) if gas_req else 0
    avg_gas_decision = int(mean(gas_dec)) if gas_dec else 0
    return {
        "count": len(req_rows),
        "decisions": len(dec_rows),
        "e2e_p50_ms": percentile(e2e, 0.5),
        "e2e_p95_ms": percentile(e2e, 0.95),
        "accreq_p50_ms": percentile(accreq, 0.5),
        "accreq_p95_ms": percentile(accreq, 0.95),
        "pdp_process_p50_us": percentile(pdp_process_us, 0.5),
        "pdp_process_p95_us": percentile(pdp_process_us, 0.95),
        "e2e_pdp_p50_ms": percentile(pdp_e2e, 0.5),
        "e2e_pdp_p95_ms": percentile(pdp_e2e, 0.95),
        "total_e2e_pdp_ms": int(pdp_e2e_total),
        "total_pdp_process_us": int(pdp_process_total_us),
        "dec_p50_ms": percentile(dec_tx, 0.5),
        "dec_p95_ms": percentile(dec_tx, 0.95),
        "throughput_rps": round(throughput, 3),
        "decision_throughput_rps": round(decision_throughput, 3),
        "avg_gas_request": avg_gas_request,
        "avg_gas_decision": avg_gas_decision,
        "avg_gas_access": avg_gas_request + avg_gas_decision,
        "total_gas_request": total_gas_request,
        "total_gas_decision": total_gas_decision,
        "total_gas_access": total_gas_request + total_gas_decision,
        "total_accreq_ms": int(total_accreq),
        "total_pdp_ms": int(total_pdp),
        "total_dec_ms": int(total_dec_tx),
    }


def summarize_total_time():
    reg_rows = read_jsonl(RAW_DIR / "aa_registration.jsonl")
    req_rows = read_jsonl(RAW_DIR / "access_request.jsonl")
    dec_rows = read_jsonl(RAW_DIR / "access_decision.jsonl")

    def reg_start_ts(row):
        r1 = normalize_ms(row.get("t_R1_send"))
        if r1 > 0:
            return r1
        return normalize_ms(row.get("t_req_received"))

    reg_starts = [reg_start_ts(r) for r in reg_rows if reg_start_ts(r) > 0]
    reg_ends = [normalize_ms(r.get("t_R5_tx_confirm")) for r in reg_rows if r.get("t_R5_tx_confirm")]
    reg_ms = max(reg_ends) - min(reg_starts) if reg_starts and reg_ends else 0

    sent_times = [normalize_ms(r.get("t_req_sent")) for r in req_rows if r.get("t_req_sent")]
    dec_times = [normalize_ms(d.get("t_dec_tx_confirm")) for d in dec_rows if d.get("t_dec_tx_confirm")]
    req_conf_times = [normalize_ms(r.get("t_req_confirm")) for r in req_rows if r.get("t_req_confirm")]
    acc_end_times = dec_times or req_conf_times
    acc_ms = max(acc_end_times) - min(sent_times) if sent_times and acc_end_times else 0

    return {
        "registration_total_ms": max(reg_ms, 0),
        "access_total_ms": max(acc_ms, 0),
    }


def read_first_line(path: Path) -> str:
    try:
        with path.open("r", encoding="utf-8") as handle:
            return handle.readline().strip()
    except Exception:
        return ""


def read_run_meta() -> dict:
    if not RUN_META_PATH.exists():
        return {}
    try:
        return json.loads(RUN_META_PATH.read_text(encoding="utf-8"))
    except Exception:
        return {}


def collect_env() -> dict:
    env = {}
    env["os"] = platform.platform()
    env["python"] = platform.python_version()
    env["cpu"] = read_cpu_model()
    env["sgx_sdk"] = read_first_line(Path("/opt/intel/sgxsdk/version"))
    env.update(read_chain_settings())
    return env


def read_cpu_model() -> str:
    try:
        with open("/proc/cpuinfo", "r", encoding="utf-8") as handle:
            for line in handle:
                if "model name" in line:
                    return line.split(":", 1)[1].strip()
    except Exception:
        pass
    return platform.processor() or "unknown"


def read_chain_settings() -> dict:
    out = {}
    rpc_url = "http://127.0.0.1:8545"
    out["chain_rpc"] = rpc_url
    out["chain_id"] = "1337"
    config_path = BASE_DIR.parent / "chain" / "scripts" / "qbft-config.json"
    try:
        cfg = json.loads(config_path.read_text(encoding="utf-8"))
        qbft = cfg.get("genesis", {}).get("config", {}).get("qbft", {})
        if qbft:
            out["block_period_s"] = qbft.get("blockperiodseconds", "")
    except Exception:
        pass
    deploy_path = BASE_DIR.parent / "chain" / "deploy" / "deployments.json"
    try:
        deployments = json.loads(deploy_path.read_text(encoding="utf-8"))
        out["registry_addr"] = deployments.get("registry", "")
        out["access_request_addr"] = deployments.get("accessRequest", "")
        out["decision_addr"] = deployments.get("decision", "")
    except Exception:
        pass
    return out


def main():
    reg = summarize_registration()
    acc = summarize_access()
    env = collect_env()
    totals = summarize_total_time()
    total_gas_system = None
    if reg and acc:
        total_gas_system = reg.get("total_gas_registration", 0) + acc.get("total_gas_access", 0)
    run_meta = read_run_meta()
    if reg:
        write_csv(
            SUMMARY_DIR / "registration.csv",
            [
                "count",
                "e2e_p50_ms",
                "e2e_p95_ms",
                "chain_p50_ms",
                "chain_p95_ms",
                "device_to_aa_p50_ms",
                "device_to_aa_p95_ms",
                "aa_processing_p50_ms",
                "aa_processing_p95_ms",
                "aa_to_pdp_p50_ms",
                "aa_to_pdp_p95_ms",
                "aa_to_chain_p50_ms",
                "aa_to_chain_p95_ms",
                "throughput_rps",
                "avg_gas",
                "total_gas_registration",
            ],
            reg,
        )
    if acc:
        write_csv(
            SUMMARY_DIR / "access.csv",
            [
                "count",
                "decisions",
                "e2e_p50_ms",
                "e2e_p95_ms",
                "accreq_p50_ms",
                "accreq_p95_ms",
                "pdp_process_p50_us",
                "pdp_process_p95_us",
                "e2e_pdp_p50_ms",
                "e2e_pdp_p95_ms",
                "total_pdp_process_us",
                "dec_p50_ms",
                "dec_p95_ms",
                "throughput_rps",
                "decision_throughput_rps",
                "avg_gas_request",
                "avg_gas_decision",
                "avg_gas_access",
                "total_gas_request",
                "total_gas_decision",
                "total_gas_access",
                "total_accreq_ms",
                "total_pdp_ms",
                "total_dec_ms",
            ],
            acc,
        )

    report_path = SUMMARY_DIR / "report.md"
    report_path.parent.mkdir(parents=True, exist_ok=True)
    with report_path.open("w", encoding="utf-8") as handle:
        handle.write("# Results Summary\n")
        handle.write("Field notes:\n")
        handle.write("- e2e_p50_ms/e2e_p95_ms: end-to-end latency from request send to decision confirm.\n")
        handle.write("- accreq_*: AccessRequest contract confirmation time (t_req_confirm - t_req_sent).\n")
        handle.write("- pdp_e2e_*: PDP evaluation end-to-end time (t_pdp_end - t_pdp_start).\n")
        handle.write("- pdp_process_*: enclave processing time (microseconds).\n")
        handle.write("- dec_*: Decision contract confirmation time (t_dec_tx_confirm - t_dec_tx_sent).\n")
        handle.write("- total_*_ms: sum of per-request step durations.\n\n")
        if run_meta:
            handle.write("## Run Config\n")
            for k, v in run_meta.items():
                handle.write(f"- {k}: {v}\n")
            handle.write("\n")
        if reg:
            handle.write("## Registration\n")
            handle.write(f"- count: {reg['count']}\n")
            handle.write(f"- e2e_p50_ms: {reg['e2e_p50_ms']}\n")
            handle.write(f"- e2e_p95_ms: {reg['e2e_p95_ms']}\n")
            handle.write(
                f"- device_to_aa_p50_ms: {reg['device_to_aa_p50_ms']} (Device -> AA request receive)\n"
            )
            handle.write(
                f"- device_to_aa_p95_ms: {reg['device_to_aa_p95_ms']} (Device -> AA request receive)\n"
            )
            handle.write(
                f"- aa_processing_p50_ms: {reg['aa_processing_p50_ms']} (AA regcred build + sign)\n"
            )
            handle.write(
                f"- aa_processing_p95_ms: {reg['aa_processing_p95_ms']} (AA regcred build + sign)\n"
            )
            handle.write(
                f"- aa_to_pdp_p50_ms: {reg['aa_to_pdp_p50_ms']} (AA -> PDP seal + commitment)\n"
            )
            handle.write(
                f"- aa_to_pdp_p95_ms: {reg['aa_to_pdp_p95_ms']} (AA -> PDP seal + commitment)\n"
            )
            handle.write(
                f"- aa_to_chain_p50_ms: {reg['aa_to_chain_p50_ms']} (AA -> chain registration, RegistryContract)\n"
            )
            handle.write(
                f"- aa_to_chain_p95_ms: {reg['aa_to_chain_p95_ms']} (AA -> chain registration, RegistryContract)\n"
            )
            handle.write(f"- throughput_rps: {reg['throughput_rps']}\n")
            handle.write(f"- avg_gas: {reg['avg_gas']} (RegistryContract)\n")
            handle.write("\n")
        if acc:
            handle.write("## Access\n")
            handle.write(f"- count: {acc['count']}\n")
            handle.write(f"- decisions: {acc['decisions']}\n")
            handle.write(f"- e2e_p50_ms: {acc['e2e_p50_ms']}\n")
            handle.write(f"- e2e_p95_ms: {acc['e2e_p95_ms']}\n")
            handle.write(
                f"- accreq_p50_ms: {acc['accreq_p50_ms']} (Request submission, client -> chain, AccessRequestContract)\n"
            )
            handle.write(
                f"- accreq_p95_ms: {acc['accreq_p95_ms']} (Request submission, client -> chain, AccessRequestContract)\n"
            )
            handle.write(
                f"- pdp_e2e_p50_ms: {acc['e2e_pdp_p50_ms']} (PDP evaluation end-to-end)\n"
            )
            handle.write(
                f"- pdp_e2e_p95_ms: {acc['e2e_pdp_p95_ms']} (PDP evaluation end-to-end)\n"
            )
            handle.write(
                f"- pdp_process_p50_us: {acc['pdp_process_p50_us']} (PDP processing, enclave)\n"
            )
            handle.write(
                f"- pdp_process_p95_us: {acc['pdp_process_p95_us']} (PDP processing, enclave)\n"
            )
            handle.write(
                f"- dec_p50_ms: {acc['dec_p50_ms']} (Decision tx confirm, fog -> chain, DecisionContract)\n"
            )
            handle.write(
                f"- dec_p95_ms: {acc['dec_p95_ms']} (Decision tx confirm, fog -> chain, DecisionContract)\n"
            )
            handle.write(f"- throughput_rps: {acc['throughput_rps']}\n")
            handle.write(f"- decision_throughput_rps: {acc['decision_throughput_rps']}\n")
            handle.write(f"- avg_gas_request: {acc['avg_gas_request']} (AccessRequestContract)\n")
            handle.write(f"- avg_gas_decision: {acc['avg_gas_decision']} (DecisionContract)\n")
            handle.write(f"- avg_gas_access: {acc['avg_gas_access']}\n")
            handle.write("\n")
        if totals and reg and acc:
            handle.write("## Total Time\n")
            handle.write("### Registration\n")
            handle.write(f"- total_device_to_aa_ms: {reg['total_device_to_aa_ms']}\n")
            handle.write(f"- total_aa_processing_ms: {reg['total_aa_processing_ms']}\n")
            handle.write(f"- total_aa_to_pdp_ms: {reg['total_aa_to_pdp_ms']}\n")
            handle.write(f"- total_aa_to_chain_ms: {reg['total_aa_to_chain_ms']}\n")
            handle.write(f"- total_registration_ms: {totals['registration_total_ms']}\n")
            handle.write("### Access\n")
            handle.write(f"- total_accreq_ms: {acc['total_accreq_ms']}\n")
            handle.write(f"- total_pdp_ms: {acc['total_pdp_ms']}\n")
            handle.write(f"- total_pdp_process_us: {acc['total_pdp_process_us']}\n")
            handle.write(f"- total_dec_ms: {acc['total_dec_ms']}\n")
            handle.write(f"- total_access_ms: {totals['access_total_ms']}\n")
            handle.write("\n")
        if total_gas_system is not None and reg and acc:
            handle.write("## Total Gas\n")
            handle.write("### Registration\n")
            handle.write(f"- total_gas_registration: {reg['total_gas_registration']}\n")
            handle.write("### Access\n")
            handle.write(f"- total_gas_accreq: {acc['total_gas_request']}\n")
            handle.write(f"- total_gas_decision: {acc['total_gas_decision']}\n")
            handle.write(f"- total_gas_access: {acc['total_gas_access']}\n")
            handle.write(f"- total_gas_system: {total_gas_system}\n")


if __name__ == "__main__":
    main()
