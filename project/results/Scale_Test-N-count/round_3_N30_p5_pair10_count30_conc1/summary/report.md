# Results Summary
Field notes:
- e2e_p50_ms/e2e_p95_ms: end-to-end latency from request send to decision confirm.
- accreq_*: AccessRequest contract confirmation time (t_req_confirm - t_req_sent).
- pdp_e2e_*: PDP evaluation end-to-end time (t_pdp_end - t_pdp_start).
- pdp_process_*: enclave processing time (microseconds).
- dec_*: Decision contract confirmation time (t_dec_tx_confirm - t_dec_tx_sent).
- total_*_ms: sum of per-request step durations.

## Run Config
- N: 30
- policy_count: 5
- run_id: run1
- seed: 42
- pairs: 10
- count: 30
- concurrency: 1
- action: READ

## Registration
- count: 30
- e2e_p50_ms: 2009
- e2e_p95_ms: 2076
- device_to_aa_p50_ms: 3 (Device -> AA request receive)
- device_to_aa_p95_ms: 3 (Device -> AA request receive)
- aa_processing_p50_ms: 1 (AA regcred build + sign)
- aa_processing_p95_ms: 1 (AA regcred build + sign)
- aa_to_pdp_p50_ms: 3 (AA -> PDP seal + commitment)
- aa_to_pdp_p95_ms: 8 (AA -> PDP seal + commitment)
- aa_to_chain_p50_ms: 1986 (AA -> chain registration, RegistryContract)
- aa_to_chain_p95_ms: 2031 (AA -> chain registration, RegistryContract)
- throughput_rps: 0.502
- avg_gas: 206847 (RegistryContract)

## Access
- count: 30
- decisions: 30
- e2e_p50_ms: 3968
- e2e_p95_ms: 4083
- accreq_p50_ms: 1986 (Request submission, client -> chain, AccessRequestContract)
- accreq_p95_ms: 2073 (Request submission, client -> chain, AccessRequestContract)
- pdp_e2e_p50_ms: 2 (PDP evaluation end-to-end)
- pdp_e2e_p95_ms: 3 (PDP evaluation end-to-end)
- pdp_process_p50_us: 529 (PDP processing, enclave)
- pdp_process_p95_us: 847 (PDP processing, enclave)
- dec_p50_ms: 848 (Decision tx confirm, fog -> chain, DecisionContract)
- dec_p95_ms: 1907 (Decision tx confirm, fog -> chain, DecisionContract)
- throughput_rps: 0.509
- decision_throughput_rps: 0.494
- avg_gas_request: 43789 (AccessRequestContract)
- avg_gas_decision: 30517 (DecisionContract)
- avg_gas_access: 74306

## Total Time
### Registration
- total_device_to_aa_ms: 79
- total_aa_processing_ms: 18
- total_aa_to_pdp_ms: 105
- total_aa_to_chain_ms: 59001
- total_registration_ms: 59774
### Access
- total_accreq_ms: 58457
- total_pdp_ms: 65
- total_pdp_process_us: 17515
- total_dec_ms: 27803
- total_access_ms: 60788

## Total Gas
### Registration
- total_gas_registration: 6205434
### Access
- total_gas_accreq: 1313682
- total_gas_decision: 915516
- total_gas_access: 2229198
- total_gas_system: 8434632
