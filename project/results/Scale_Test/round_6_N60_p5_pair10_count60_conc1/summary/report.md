# Results Summary
Field notes:
- e2e_p50_ms/e2e_p95_ms: end-to-end latency from request send to decision confirm.
- accreq_*: AccessRequest contract confirmation time (t_req_confirm - t_req_sent).
- pdp_e2e_*: PDP evaluation end-to-end time (t_pdp_end - t_pdp_start).
- pdp_process_*: enclave processing time (microseconds).
- dec_*: Decision contract confirmation time (t_dec_tx_confirm - t_dec_tx_sent).
- total_*_ms: sum of per-request step durations.

## Run Config
- N: 60
- policy_count: 5
- run_id: run1
- seed: 42
- pairs: 10
- count: 60
- concurrency: 1
- action: READ

## Registration
- count: 60
- e2e_p50_ms: 2009
- e2e_p95_ms: 2082
- device_to_aa_p50_ms: 3 (Device -> AA request receive)
- device_to_aa_p95_ms: 3 (Device -> AA request receive)
- aa_processing_p50_ms: 1 (AA regcred build + sign)
- aa_processing_p95_ms: 1 (AA regcred build + sign)
- aa_to_pdp_p50_ms: 3 (AA -> PDP seal + commitment)
- aa_to_pdp_p95_ms: 4 (AA -> PDP seal + commitment)
- aa_to_chain_p50_ms: 1989 (AA -> chain registration, RegistryContract)
- aa_to_chain_p95_ms: 2037 (AA -> chain registration, RegistryContract)
- throughput_rps: 0.5
- avg_gas: 206848 (RegistryContract)

## Access
- count: 60
- decisions: 60
- e2e_p50_ms: 3996
- e2e_p95_ms: 4076
- accreq_p50_ms: 1976 (Request submission, client -> chain, AccessRequestContract)
- accreq_p95_ms: 2068 (Request submission, client -> chain, AccessRequestContract)
- pdp_e2e_p50_ms: 2 (PDP evaluation end-to-end)
- pdp_e2e_p95_ms: 3 (PDP evaluation end-to-end)
- pdp_process_p50_us: 512 (PDP processing, enclave)
- pdp_process_p95_us: 771 (PDP processing, enclave)
- dec_p50_ms: 957 (Decision tx confirm, fog -> chain, DecisionContract)
- dec_p95_ms: 1904 (Decision tx confirm, fog -> chain, DecisionContract)
- throughput_rps: 0.505
- decision_throughput_rps: 0.497
- avg_gas_request: 43787 (AccessRequestContract)
- avg_gas_decision: 30513 (DecisionContract)
- avg_gas_access: 74300

## Total Time
### Registration
- total_device_to_aa_ms: 149
- total_aa_processing_ms: 45
- total_aa_to_pdp_ms: 167
- total_aa_to_chain_ms: 118509
- total_registration_ms: 120054
### Access
- total_accreq_ms: 117977
- total_pdp_ms: 126
- total_pdp_process_us: 32927
- total_dec_ms: 62642
- total_access_ms: 120741

## Total Gas
### Registration
- total_gas_registration: 12410904
### Access
- total_gas_accreq: 2627232
- total_gas_decision: 1830792
- total_gas_access: 4458024
- total_gas_system: 16868928
