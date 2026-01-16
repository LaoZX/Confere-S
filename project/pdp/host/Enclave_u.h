#ifndef ENCLAVE_U_H__
#define ENCLAVE_U_H__

#include <stdint.h>
#include <wchar.h>
#include <stddef.h>
#include <string.h>
#include "sgx_edger8r.h" /* for sgx_status_t etc. */


#include <stdlib.h> /* for size_t */

#define SGX_CAST(type, item) ((type)(item))

#ifdef __cplusplus
extern "C" {
#endif

#ifndef OCALL_PRINT_DEFINED__
#define OCALL_PRINT_DEFINED__
void SGX_UBRIDGE(SGX_NOCONVENTION, ocall_print, (const char* str));
#endif
#ifndef SGX_OC_CPUIDEX_DEFINED__
#define SGX_OC_CPUIDEX_DEFINED__
void SGX_UBRIDGE(SGX_CDECL, sgx_oc_cpuidex, (int cpuinfo[4], int leaf, int subleaf));
#endif
#ifndef SGX_THREAD_WAIT_UNTRUSTED_EVENT_OCALL_DEFINED__
#define SGX_THREAD_WAIT_UNTRUSTED_EVENT_OCALL_DEFINED__
int SGX_UBRIDGE(SGX_CDECL, sgx_thread_wait_untrusted_event_ocall, (const void* self));
#endif
#ifndef SGX_THREAD_SET_UNTRUSTED_EVENT_OCALL_DEFINED__
#define SGX_THREAD_SET_UNTRUSTED_EVENT_OCALL_DEFINED__
int SGX_UBRIDGE(SGX_CDECL, sgx_thread_set_untrusted_event_ocall, (const void* waiter));
#endif
#ifndef SGX_THREAD_SETWAIT_UNTRUSTED_EVENTS_OCALL_DEFINED__
#define SGX_THREAD_SETWAIT_UNTRUSTED_EVENTS_OCALL_DEFINED__
int SGX_UBRIDGE(SGX_CDECL, sgx_thread_setwait_untrusted_events_ocall, (const void* waiter, const void* self));
#endif
#ifndef SGX_THREAD_SET_MULTIPLE_UNTRUSTED_EVENTS_OCALL_DEFINED__
#define SGX_THREAD_SET_MULTIPLE_UNTRUSTED_EVENTS_OCALL_DEFINED__
int SGX_UBRIDGE(SGX_CDECL, sgx_thread_set_multiple_untrusted_events_ocall, (const void** waiters, size_t total));
#endif

sgx_status_t ecall_get_or_create_key(sgx_enclave_id_t eid, sgx_status_t* retval, uint8_t* sealed_in, uint32_t sealed_in_len, uint8_t* sealed_out, uint32_t sealed_out_len, uint32_t* sealed_out_size, uint8_t* pubkey_out);
sgx_status_t ecall_register(sgx_enclave_id_t eid, sgx_status_t* retval, uint8_t* regcred, uint32_t regcred_len, uint8_t* sig_aa, uint32_t sig_len, uint8_t* attr_sealed, uint32_t attr_sealed_len, uint8_t* policy_sealed, uint32_t policy_sealed_len, uint32_t* attr_sealed_size, uint32_t* policy_sealed_size, uint8_t* attr_commit, uint8_t* policy_commit, uint32_t* subject_ver, uint32_t* policy_ver);
sgx_status_t ecall_evaluate(sgx_enclave_id_t eid, sgx_status_t* retval, uint8_t* req_id, uint32_t req_id_len, uint8_t* subject_uid, uint32_t subject_uid_len, uint8_t* object_uid, uint32_t object_uid_len, uint8_t* action, uint32_t action_len, uint8_t* env_json, uint32_t env_len, uint8_t* decision, uint32_t* reason_code, uint32_t* subject_ver, uint32_t* policy_ver, uint8_t* decision_hash, uint8_t* sig_tee);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif
