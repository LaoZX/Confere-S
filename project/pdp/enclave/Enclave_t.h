#ifndef ENCLAVE_T_H__
#define ENCLAVE_T_H__

#include <stdint.h>
#include <wchar.h>
#include <stddef.h>
#include "sgx_edger8r.h" /* for sgx_ocall etc. */


#include <stdlib.h> /* for size_t */

#define SGX_CAST(type, item) ((type)(item))

#ifdef __cplusplus
extern "C" {
#endif

sgx_status_t ecall_get_or_create_key(uint8_t* sealed_in, uint32_t sealed_in_len, uint8_t* sealed_out, uint32_t sealed_out_len, uint32_t* sealed_out_size, uint8_t* pubkey_out);
sgx_status_t ecall_register(uint8_t* regcred, uint32_t regcred_len, uint8_t* sig_aa, uint32_t sig_len, uint8_t* attr_sealed, uint32_t attr_sealed_len, uint8_t* policy_sealed, uint32_t policy_sealed_len, uint32_t* attr_sealed_size, uint32_t* policy_sealed_size, uint8_t* attr_commit, uint8_t* policy_commit, uint32_t* subject_ver, uint32_t* policy_ver);
sgx_status_t ecall_evaluate(uint8_t* req_id, uint32_t req_id_len, uint8_t* subject_uid, uint32_t subject_uid_len, uint8_t* object_uid, uint32_t object_uid_len, uint8_t* action, uint32_t action_len, uint8_t* env_json, uint32_t env_len, uint8_t* decision, uint32_t* reason_code, uint32_t* subject_ver, uint32_t* policy_ver, uint8_t* decision_hash, uint8_t* sig_tee);

sgx_status_t SGX_CDECL ocall_print(const char* str);
sgx_status_t SGX_CDECL sgx_oc_cpuidex(int cpuinfo[4], int leaf, int subleaf);
sgx_status_t SGX_CDECL sgx_thread_wait_untrusted_event_ocall(int* retval, const void* self);
sgx_status_t SGX_CDECL sgx_thread_set_untrusted_event_ocall(int* retval, const void* waiter);
sgx_status_t SGX_CDECL sgx_thread_setwait_untrusted_events_ocall(int* retval, const void* waiter, const void* self);
sgx_status_t SGX_CDECL sgx_thread_set_multiple_untrusted_events_ocall(int* retval, const void** waiters, size_t total);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif
