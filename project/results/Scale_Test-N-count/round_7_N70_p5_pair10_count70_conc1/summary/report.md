# Results Summary
Field notes:
- e2e_p50_ms/e2e_p95_ms: end-to-end latency from request send to decision confirm.
- accreq_*: AccessRequest contract confirmation time (t_req_confirm - t_req_sent).
- pdp_e2e_*: PDP evaluation end-to-end time (t_pdp_end - t_pdp_start).
- pdp_process_*: enclave processing time (microseconds).
- dec_*: Decision contract confirmation time (t_dec_tx_confirm - t_dec_tx_sent).
- total_*_ms: sum of per-request step durations.

## Run Config
- N: 70
- policy_count: 5
- run_id: run1
- seed: 42
- pairs: 10
- count: 70
- concurrency: 1
- action: READ

## Registration
- count: 70
- e2e_p50_ms: 2006
- e2e_p95_ms: 2067
- device_to_aa_p50_ms: 2 (Device -> AA request receive)
- device_to_aa_p95_ms: 3 (Device -> AA request receive)
- aa_processing_p50_ms: 1 (AA regcred build + sign)
- aa_processing_p95_ms: 1 (AA regcred build + sign)
- aa_to_pdp_p50_ms: 3 (AA -> PDP seal + commitment)
- aa_to_pdp_p95_ms: 7 (AA -> PDP seal + commitment)
- aa_to_chain_p50_ms: 1988 (AA -> chain registration, RegistryContract)
- aa_to_chain_p95_ms: 2039 (AA -> chain registration, RegistryContract)
- throughput_rps: 0.502
- avg_gas: 206849 (RegistryContract)

## Access
- count: 70
- decisions: 70
- e2e_p50_ms: 4007
- e2e_p95_ms: 5965
- accreq_p50_ms: 1973 (Request submission, client -> chain, AccessRequestContract)
- accreq_p95_ms: 2075 (Request submission, client -> chain, AccessRequestContract)
- pdp_e2e_p50_ms: 2 (PDP evaluation end-to-end)
- pdp_e2e_p95_ms: 3 (PDP evaluation end-to-end)
- pdp_process_p50_us: 528 (PDP processing, enclave)
- pdp_process_p95_us: 859 (PDP processing, enclave)
- dec_p50_ms: 1045 (Decision tx confirm, fog -> chain, DecisionContract)
- dec_p95_ms: 2024 (Decision tx confirm, fog -> chain, DecisionContract)
- throughput_rps: 0.504
- decision_throughput_rps: 0.497
- avg_gas_request: 43790 (AccessRequestContract)
- avg_gas_decision: 30514 (DecisionContract)
- avg_gas_access: 74304

## Total Time
### Registration
- total_device_to_aa_ms: 172
- total_aa_processing_ms: 64
- total_aa_to_pdp_ms: 211
- total_aa_to_chain_ms: 137583
- total_registration_ms: 139344
### Access
- total_accreq_ms: 137902
- total_pdp_ms: 153
- total_pdp_process_us: 39631
- total_dec_ms: 76884
- total_access_ms: 140872

## Total Gas
### Registration
- total_gas_registration: 14479446
### Access
- total_gas_accreq: 3065330
- total_gas_decision: 2136040
- total_gas_access: 5201370
- total_gas_system: 19680816
