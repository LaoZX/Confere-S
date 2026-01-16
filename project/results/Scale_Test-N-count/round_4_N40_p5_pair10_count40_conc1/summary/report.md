# Results Summary
Field notes:
- e2e_p50_ms/e2e_p95_ms: end-to-end latency from request send to decision confirm.
- accreq_*: AccessRequest contract confirmation time (t_req_confirm - t_req_sent).
- pdp_e2e_*: PDP evaluation end-to-end time (t_pdp_end - t_pdp_start).
- pdp_process_*: enclave processing time (microseconds).
- dec_*: Decision contract confirmation time (t_dec_tx_confirm - t_dec_tx_sent).
- total_*_ms: sum of per-request step durations.

## Run Config
- N: 40
- policy_count: 5
- run_id: run1
- seed: 42
- pairs: 10
- count: 40
- concurrency: 1
- action: READ

## Registration
- count: 40
- e2e_p50_ms: 2012
- e2e_p95_ms: 2062
- device_to_aa_p50_ms: 3 (Device -> AA request receive)
- device_to_aa_p95_ms: 3 (Device -> AA request receive)
- aa_processing_p50_ms: 1 (AA regcred build + sign)
- aa_processing_p95_ms: 1 (AA regcred build + sign)
- aa_to_pdp_p50_ms: 2 (AA -> PDP seal + commitment)
- aa_to_pdp_p95_ms: 5 (AA -> PDP seal + commitment)
- aa_to_chain_p50_ms: 1991 (AA -> chain registration, RegistryContract)
- aa_to_chain_p95_ms: 2032 (AA -> chain registration, RegistryContract)
- throughput_rps: 0.499
- avg_gas: 206849 (RegistryContract)

## Access
- count: 40
- decisions: 40
- e2e_p50_ms: 3993
- e2e_p95_ms: 5929
- accreq_p50_ms: 1982 (Request submission, client -> chain, AccessRequestContract)
- accreq_p95_ms: 2071 (Request submission, client -> chain, AccessRequestContract)
- pdp_e2e_p50_ms: 2 (PDP evaluation end-to-end)
- pdp_e2e_p95_ms: 3 (PDP evaluation end-to-end)
- pdp_process_p50_us: 518 (PDP processing, enclave)
- pdp_process_p95_us: 896 (PDP processing, enclave)
- dec_p50_ms: 998 (Decision tx confirm, fog -> chain, DecisionContract)
- dec_p95_ms: 2008 (Decision tx confirm, fog -> chain, DecisionContract)
- throughput_rps: 0.507
- decision_throughput_rps: 0.495
- avg_gas_request: 43790 (AccessRequestContract)
- avg_gas_decision: 30514 (DecisionContract)
- avg_gas_access: 74304

## Total Time
### Registration
- total_device_to_aa_ms: 100
- total_aa_processing_ms: 29
- total_aa_to_pdp_ms: 115
- total_aa_to_chain_ms: 79136
- total_registration_ms: 80147
### Access
- total_accreq_ms: 78296
- total_pdp_ms: 89
- total_pdp_process_us: 24205
- total_dec_ms: 41002
- total_access_ms: 80866

## Total Gas
### Registration
- total_gas_registration: 8273964
### Access
- total_gas_accreq: 1751612
- total_gas_decision: 1220560
- total_gas_access: 2972172
- total_gas_system: 11246136
