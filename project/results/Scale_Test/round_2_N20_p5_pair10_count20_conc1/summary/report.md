# Results Summary
Field notes:
- e2e_p50_ms/e2e_p95_ms: end-to-end latency from request send to decision confirm.
- accreq_*: AccessRequest contract confirmation time (t_req_confirm - t_req_sent).
- pdp_e2e_*: PDP evaluation end-to-end time (t_pdp_end - t_pdp_start).
- pdp_process_*: enclave processing time (microseconds).
- dec_*: Decision contract confirmation time (t_dec_tx_confirm - t_dec_tx_sent).
- total_*_ms: sum of per-request step durations.

## Run Config
- N: 20
- policy_count: 5
- run_id: run1
- seed: 42
- pairs: 10
- count: 20
- concurrency: 1
- action: READ

## Registration
- count: 20
- e2e_p50_ms: 2005
- e2e_p95_ms: 2054
- device_to_aa_p50_ms: 2 (Device -> AA request receive)
- device_to_aa_p95_ms: 3 (Device -> AA request receive)
- aa_processing_p50_ms: 0 (AA regcred build + sign)
- aa_processing_p95_ms: 1 (AA regcred build + sign)
- aa_to_pdp_p50_ms: 2 (AA -> PDP seal + commitment)
- aa_to_pdp_p95_ms: 4 (AA -> PDP seal + commitment)
- aa_to_chain_p50_ms: 1990 (AA -> chain registration, RegistryContract)
- aa_to_chain_p95_ms: 2025 (AA -> chain registration, RegistryContract)
- throughput_rps: 0.502
- avg_gas: 206848 (RegistryContract)

## Access
- count: 20
- decisions: 20
- e2e_p50_ms: 3990
- e2e_p95_ms: 5942
- accreq_p50_ms: 1992 (Request submission, client -> chain, AccessRequestContract)
- accreq_p95_ms: 2033 (Request submission, client -> chain, AccessRequestContract)
- pdp_e2e_p50_ms: 2 (PDP evaluation end-to-end)
- pdp_e2e_p95_ms: 3 (PDP evaluation end-to-end)
- pdp_process_p50_us: 521 (PDP processing, enclave)
- pdp_process_p95_us: 761 (PDP processing, enclave)
- dec_p50_ms: 1071 (Decision tx confirm, fog -> chain, DecisionContract)
- dec_p95_ms: 1957 (Decision tx confirm, fog -> chain, DecisionContract)
- throughput_rps: 0.515
- decision_throughput_rps: 0.49
- avg_gas_request: 43787 (AccessRequestContract)
- avg_gas_decision: 30514 (DecisionContract)
- avg_gas_access: 74301

## Total Time
### Registration
- total_device_to_aa_ms: 48
- total_aa_processing_ms: 9
- total_aa_to_pdp_ms: 54
- total_aa_to_chain_ms: 39383
- total_registration_ms: 39839
### Access
- total_accreq_ms: 38564
- total_pdp_ms: 43
- total_pdp_process_us: 10988
- total_dec_ms: 20996
- total_access_ms: 40812

## Total Gas
### Registration
- total_gas_registration: 4136964
### Access
- total_gas_accreq: 875740
- total_gas_decision: 610280
- total_gas_access: 1486020
- total_gas_system: 5622984
