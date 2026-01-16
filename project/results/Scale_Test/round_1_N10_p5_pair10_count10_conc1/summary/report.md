# Results Summary
Field notes:
- e2e_p50_ms/e2e_p95_ms: end-to-end latency from request send to decision confirm.
- accreq_*: AccessRequest contract confirmation time (t_req_confirm - t_req_sent).
- pdp_e2e_*: PDP evaluation end-to-end time (t_pdp_end - t_pdp_start).
- pdp_process_*: enclave processing time (microseconds).
- dec_*: Decision contract confirmation time (t_dec_tx_confirm - t_dec_tx_sent).
- total_*_ms: sum of per-request step durations.

## Run Config
- N: 10
- policy_count: 5
- run_id: run1
- seed: 42
- pairs: 10
- count: 10
- concurrency: 1
- action: READ

## Registration
- count: 10
- e2e_p50_ms: 2001
- e2e_p95_ms: 2036
- device_to_aa_p50_ms: 2 (Device -> AA request receive)
- device_to_aa_p95_ms: 3 (Device -> AA request receive)
- aa_processing_p50_ms: 0 (AA regcred build + sign)
- aa_processing_p95_ms: 1 (AA regcred build + sign)
- aa_to_pdp_p50_ms: 2 (AA -> PDP seal + commitment)
- aa_to_pdp_p95_ms: 5 (AA -> PDP seal + commitment)
- aa_to_chain_p50_ms: 1975 (AA -> chain registration, RegistryContract)
- aa_to_chain_p95_ms: 2004 (AA -> chain registration, RegistryContract)
- throughput_rps: 0.538
- avg_gas: 206850 (RegistryContract)

## Access
- count: 10
- decisions: 10
- e2e_p50_ms: 3981
- e2e_p95_ms: 4106
- accreq_p50_ms: 1977 (Request submission, client -> chain, AccessRequestContract)
- accreq_p95_ms: 2083 (Request submission, client -> chain, AccessRequestContract)
- pdp_e2e_p50_ms: 2 (PDP evaluation end-to-end)
- pdp_e2e_p95_ms: 3 (PDP evaluation end-to-end)
- pdp_process_p50_us: 549 (PDP processing, enclave)
- pdp_process_p95_us: 638 (PDP processing, enclave)
- dec_p50_ms: 846 (Decision tx confirm, fog -> chain, DecisionContract)
- dec_p95_ms: 1150 (Decision tx confirm, fog -> chain, DecisionContract)
- throughput_rps: 0.533
- decision_throughput_rps: 0.483
- avg_gas_request: 43790 (AccessRequestContract)
- avg_gas_decision: 30512 (DecisionContract)
- avg_gas_access: 74302

## Total Time
### Registration
- total_device_to_aa_ms: 23
- total_aa_processing_ms: 5
- total_aa_to_pdp_ms: 26
- total_aa_to_chain_ms: 18367
- total_registration_ms: 18580
### Access
- total_accreq_ms: 18644
- total_pdp_ms: 21
- total_pdp_process_us: 5478
- total_dec_ms: 8329
- total_access_ms: 20721

## Total Gas
### Registration
- total_gas_registration: 2068506
### Access
- total_gas_accreq: 437906
- total_gas_decision: 305128
- total_gas_access: 743034
- total_gas_system: 2811540
