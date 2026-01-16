# Results Summary
Field notes:
- e2e_p50_ms/e2e_p95_ms: end-to-end latency from request send to decision confirm.
- accreq_*: AccessRequest contract confirmation time (t_req_confirm - t_req_sent).
- pdp_e2e_*: PDP evaluation end-to-end time (t_pdp_end - t_pdp_start).
- pdp_process_*: enclave processing time (microseconds).
- dec_*: Decision contract confirmation time (t_dec_tx_confirm - t_dec_tx_sent).
- total_*_ms: sum of per-request step durations.

## Run Config
- N: 80
- policy_count: 5
- run_id: run1
- seed: 42
- pairs: 10
- count: 80
- concurrency: 1
- action: READ

## Registration
- count: 80
- e2e_p50_ms: 2002
- e2e_p95_ms: 2050
- device_to_aa_p50_ms: 2 (Device -> AA request receive)
- device_to_aa_p95_ms: 3 (Device -> AA request receive)
- aa_processing_p50_ms: 1 (AA regcred build + sign)
- aa_processing_p95_ms: 2 (AA regcred build + sign)
- aa_to_pdp_p50_ms: 3 (AA -> PDP seal + commitment)
- aa_to_pdp_p95_ms: 4 (AA -> PDP seal + commitment)
- aa_to_chain_p50_ms: 1983 (AA -> chain registration, RegistryContract)
- aa_to_chain_p95_ms: 2024 (AA -> chain registration, RegistryContract)
- throughput_rps: 0.501
- avg_gas: 206849 (RegistryContract)

## Access
- count: 80
- decisions: 80
- e2e_p50_ms: 3989
- e2e_p95_ms: 5979
- accreq_p50_ms: 1975 (Request submission, client -> chain, AccessRequestContract)
- accreq_p95_ms: 2076 (Request submission, client -> chain, AccessRequestContract)
- pdp_e2e_p50_ms: 2 (PDP evaluation end-to-end)
- pdp_e2e_p95_ms: 3 (PDP evaluation end-to-end)
- pdp_process_p50_us: 527 (PDP processing, enclave)
- pdp_process_p95_us: 815 (PDP processing, enclave)
- dec_p50_ms: 957 (Decision tx confirm, fog -> chain, DecisionContract)
- dec_p95_ms: 1986 (Decision tx confirm, fog -> chain, DecisionContract)
- throughput_rps: 0.504
- decision_throughput_rps: 0.497
- avg_gas_request: 43790 (AccessRequestContract)
- avg_gas_decision: 30513 (DecisionContract)
- avg_gas_access: 74303

## Total Time
### Registration
- total_device_to_aa_ms: 189
- total_aa_processing_ms: 74
- total_aa_to_pdp_ms: 213
- total_aa_to_chain_ms: 157672
- total_registration_ms: 159606
### Access
- total_accreq_ms: 157822
- total_pdp_ms: 167
- total_pdp_process_us: 44702
- total_dec_ms: 82141
- total_access_ms: 160844

## Total Gas
### Registration
- total_gas_registration: 16547928
### Access
- total_gas_accreq: 3503224
- total_gas_decision: 2441108
- total_gas_access: 5944332
- total_gas_system: 22492260
