# Results Summary
Field notes:
- e2e_p50_ms/e2e_p95_ms: end-to-end latency from request send to decision confirm.
- accreq_*: AccessRequest contract confirmation time (t_req_confirm - t_req_sent).
- pdp_e2e_*: PDP evaluation end-to-end time (t_pdp_end - t_pdp_start).
- pdp_process_*: enclave processing time (microseconds).
- dec_*: Decision contract confirmation time (t_dec_tx_confirm - t_dec_tx_sent).
- total_*_ms: sum of per-request step durations.

## Run Config
- N: 50
- policy_count: 5
- run_id: run1
- seed: 42
- pairs: 10
- count: 50
- concurrency: 1
- action: READ

## Registration
- count: 50
- e2e_p50_ms: 2008
- e2e_p95_ms: 2059
- device_to_aa_p50_ms: 2 (Device -> AA request receive)
- device_to_aa_p95_ms: 3 (Device -> AA request receive)
- aa_processing_p50_ms: 1 (AA regcred build + sign)
- aa_processing_p95_ms: 1 (AA regcred build + sign)
- aa_to_pdp_p50_ms: 3 (AA -> PDP seal + commitment)
- aa_to_pdp_p95_ms: 6 (AA -> PDP seal + commitment)
- aa_to_chain_p50_ms: 1987 (AA -> chain registration, RegistryContract)
- aa_to_chain_p95_ms: 2032 (AA -> chain registration, RegistryContract)
- throughput_rps: 0.501
- avg_gas: 206847 (RegistryContract)

## Access
- count: 50
- decisions: 50
- e2e_p50_ms: 3985
- e2e_p95_ms: 6010
- accreq_p50_ms: 1982 (Request submission, client -> chain, AccessRequestContract)
- accreq_p95_ms: 2077 (Request submission, client -> chain, AccessRequestContract)
- pdp_e2e_p50_ms: 2 (PDP evaluation end-to-end)
- pdp_e2e_p95_ms: 3 (PDP evaluation end-to-end)
- pdp_process_p50_us: 526 (PDP processing, enclave)
- pdp_process_p95_us: 876 (PDP processing, enclave)
- dec_p50_ms: 1063 (Decision tx confirm, fog -> chain, DecisionContract)
- dec_p95_ms: 1987 (Decision tx confirm, fog -> chain, DecisionContract)
- throughput_rps: 0.505
- decision_throughput_rps: 0.495
- avg_gas_request: 43786 (AccessRequestContract)
- avg_gas_decision: 30513 (DecisionContract)
- avg_gas_access: 74299

## Total Time
### Registration
- total_device_to_aa_ms: 123
- total_aa_processing_ms: 35
- total_aa_to_pdp_ms: 142
- total_aa_to_chain_ms: 98602
- total_registration_ms: 99880
### Access
- total_accreq_ms: 98262
- total_pdp_ms: 115
- total_pdp_process_us: 29079
- total_dec_ms: 55924
- total_access_ms: 100934

## Total Gas
### Registration
- total_gas_registration: 10342350
### Access
- total_gas_accreq: 2189302
- total_gas_decision: 1525676
- total_gas_access: 3714978
- total_gas_system: 14057328
