# Results Summary
Field notes:
- e2e_p50_ms/e2e_p95_ms: end-to-end latency from request send to decision confirm.
- accreq_*: AccessRequest contract confirmation time (t_req_confirm - t_req_sent).
- pdp_e2e_*: PDP evaluation end-to-end time (t_pdp_end - t_pdp_start).
- pdp_process_*: enclave processing time (microseconds).
- dec_*: Decision contract confirmation time (t_dec_tx_confirm - t_dec_tx_sent).
- total_*_ms: sum of per-request step durations.

## Run Config
- N: 90
- policy_count: 5
- run_id: run1
- seed: 42
- pairs: 10
- count: 90
- concurrency: 1
- action: READ

## Registration
- count: 90
- e2e_p50_ms: 2002
- e2e_p95_ms: 2059
- device_to_aa_p50_ms: 2 (Device -> AA request receive)
- device_to_aa_p95_ms: 3 (Device -> AA request receive)
- aa_processing_p50_ms: 1 (AA regcred build + sign)
- aa_processing_p95_ms: 2 (AA regcred build + sign)
- aa_to_pdp_p50_ms: 2 (AA -> PDP seal + commitment)
- aa_to_pdp_p95_ms: 4 (AA -> PDP seal + commitment)
- aa_to_chain_p50_ms: 1979 (AA -> chain registration, RegistryContract)
- aa_to_chain_p95_ms: 2033 (AA -> chain registration, RegistryContract)
- throughput_rps: 0.501
- avg_gas: 206848 (RegistryContract)

## Access
- count: 90
- decisions: 90
- e2e_p50_ms: 3982
- e2e_p95_ms: 4086
- accreq_p50_ms: 1975 (Request submission, client -> chain, AccessRequestContract)
- accreq_p95_ms: 2075 (Request submission, client -> chain, AccessRequestContract)
- pdp_e2e_p50_ms: 2 (PDP evaluation end-to-end)
- pdp_e2e_p95_ms: 3 (PDP evaluation end-to-end)
- pdp_process_p50_us: 539 (PDP processing, enclave)
- pdp_process_p95_us: 865 (PDP processing, enclave)
- dec_p50_ms: 1054 (Decision tx confirm, fog -> chain, DecisionContract)
- dec_p95_ms: 2001 (Decision tx confirm, fog -> chain, DecisionContract)
- throughput_rps: 0.503
- decision_throughput_rps: 0.498
- avg_gas_request: 43789 (AccessRequestContract)
- avg_gas_decision: 30514 (DecisionContract)
- avg_gas_access: 74303

## Total Time
### Registration
- total_device_to_aa_ms: 215
- total_aa_processing_ms: 87
- total_aa_to_pdp_ms: 247
- total_aa_to_chain_ms: 177460
- total_registration_ms: 179620
### Access
- total_accreq_ms: 177543
- total_pdp_ms: 188
- total_pdp_process_us: 52836
- total_dec_ms: 96499
- total_access_ms: 180833

## Total Gas
### Registration
- total_gas_registration: 18616338
### Access
- total_gas_accreq: 3941082
- total_gas_decision: 2746272
- total_gas_access: 6687354
- total_gas_system: 25303692
