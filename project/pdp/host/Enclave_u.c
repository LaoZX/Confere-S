#include "Enclave_u.h"
#include <errno.h>

typedef struct ms_ecall_get_or_create_key_t {
	sgx_status_t ms_retval;
	uint8_t* ms_sealed_in;
	uint32_t ms_sealed_in_len;
	uint8_t* ms_sealed_out;
	uint32_t ms_sealed_out_len;
	uint32_t* ms_sealed_out_size;
	uint8_t* ms_pubkey_out;
} ms_ecall_get_or_create_key_t;

typedef struct ms_ecall_register_t {
	sgx_status_t ms_retval;
	uint8_t* ms_regcred;
	uint32_t ms_regcred_len;
	uint8_t* ms_sig_aa;
	uint32_t ms_sig_len;
	uint8_t* ms_attr_sealed;
	uint32_t ms_attr_sealed_len;
	uint8_t* ms_policy_sealed;
	uint32_t ms_policy_sealed_len;
	uint32_t* ms_attr_sealed_size;
	uint32_t* ms_policy_sealed_size;
	uint8_t* ms_attr_commit;
	uint8_t* ms_policy_commit;
	uint32_t* ms_subject_ver;
	uint32_t* ms_policy_ver;
} ms_ecall_register_t;

typedef struct ms_ecall_evaluate_t {
	sgx_status_t ms_retval;
	uint8_t* ms_req_id;
	uint32_t ms_req_id_len;
	uint8_t* ms_subject_uid;
	uint32_t ms_subject_uid_len;
	uint8_t* ms_object_uid;
	uint32_t ms_object_uid_len;
	uint8_t* ms_action;
	uint32_t ms_action_len;
	uint8_t* ms_env_json;
	uint32_t ms_env_len;
	uint8_t* ms_decision;
	uint32_t* ms_reason_code;
	uint32_t* ms_subject_ver;
	uint32_t* ms_policy_ver;
	uint8_t* ms_decision_hash;
	uint8_t* ms_sig_tee;
} ms_ecall_evaluate_t;

typedef struct ms_ocall_print_t {
	const char* ms_str;
} ms_ocall_print_t;

typedef struct ms_sgx_oc_cpuidex_t {
	int* ms_cpuinfo;
	int ms_leaf;
	int ms_subleaf;
} ms_sgx_oc_cpuidex_t;

typedef struct ms_sgx_thread_wait_untrusted_event_ocall_t {
	int ms_retval;
	const void* ms_self;
} ms_sgx_thread_wait_untrusted_event_ocall_t;

typedef struct ms_sgx_thread_set_untrusted_event_ocall_t {
	int ms_retval;
	const void* ms_waiter;
} ms_sgx_thread_set_untrusted_event_ocall_t;

typedef struct ms_sgx_thread_setwait_untrusted_events_ocall_t {
	int ms_retval;
	const void* ms_waiter;
	const void* ms_self;
} ms_sgx_thread_setwait_untrusted_events_ocall_t;

typedef struct ms_sgx_thread_set_multiple_untrusted_events_ocall_t {
	int ms_retval;
	const void** ms_waiters;
	size_t ms_total;
} ms_sgx_thread_set_multiple_untrusted_events_ocall_t;

static sgx_status_t SGX_CDECL Enclave_ocall_print(void* pms)
{
	ms_ocall_print_t* ms = SGX_CAST(ms_ocall_print_t*, pms);
	ocall_print(ms->ms_str);

	return SGX_SUCCESS;
}

static sgx_status_t SGX_CDECL Enclave_sgx_oc_cpuidex(void* pms)
{
	ms_sgx_oc_cpuidex_t* ms = SGX_CAST(ms_sgx_oc_cpuidex_t*, pms);
	sgx_oc_cpuidex(ms->ms_cpuinfo, ms->ms_leaf, ms->ms_subleaf);

	return SGX_SUCCESS;
}

static sgx_status_t SGX_CDECL Enclave_sgx_thread_wait_untrusted_event_ocall(void* pms)
{
	ms_sgx_thread_wait_untrusted_event_ocall_t* ms = SGX_CAST(ms_sgx_thread_wait_untrusted_event_ocall_t*, pms);
	ms->ms_retval = sgx_thread_wait_untrusted_event_ocall(ms->ms_self);

	return SGX_SUCCESS;
}

static sgx_status_t SGX_CDECL Enclave_sgx_thread_set_untrusted_event_ocall(void* pms)
{
	ms_sgx_thread_set_untrusted_event_ocall_t* ms = SGX_CAST(ms_sgx_thread_set_untrusted_event_ocall_t*, pms);
	ms->ms_retval = sgx_thread_set_untrusted_event_ocall(ms->ms_waiter);

	return SGX_SUCCESS;
}

static sgx_status_t SGX_CDECL Enclave_sgx_thread_setwait_untrusted_events_ocall(void* pms)
{
	ms_sgx_thread_setwait_untrusted_events_ocall_t* ms = SGX_CAST(ms_sgx_thread_setwait_untrusted_events_ocall_t*, pms);
	ms->ms_retval = sgx_thread_setwait_untrusted_events_ocall(ms->ms_waiter, ms->ms_self);

	return SGX_SUCCESS;
}

static sgx_status_t SGX_CDECL Enclave_sgx_thread_set_multiple_untrusted_events_ocall(void* pms)
{
	ms_sgx_thread_set_multiple_untrusted_events_ocall_t* ms = SGX_CAST(ms_sgx_thread_set_multiple_untrusted_events_ocall_t*, pms);
	ms->ms_retval = sgx_thread_set_multiple_untrusted_events_ocall(ms->ms_waiters, ms->ms_total);

	return SGX_SUCCESS;
}

static const struct {
	size_t nr_ocall;
	void * table[6];
} ocall_table_Enclave = {
	6,
	{
		(void*)Enclave_ocall_print,
		(void*)Enclave_sgx_oc_cpuidex,
		(void*)Enclave_sgx_thread_wait_untrusted_event_ocall,
		(void*)Enclave_sgx_thread_set_untrusted_event_ocall,
		(void*)Enclave_sgx_thread_setwait_untrusted_events_ocall,
		(void*)Enclave_sgx_thread_set_multiple_untrusted_events_ocall,
	}
};
sgx_status_t ecall_get_or_create_key(sgx_enclave_id_t eid, sgx_status_t* retval, uint8_t* sealed_in, uint32_t sealed_in_len, uint8_t* sealed_out, uint32_t sealed_out_len, uint32_t* sealed_out_size, uint8_t* pubkey_out)
{
	sgx_status_t status;
	ms_ecall_get_or_create_key_t ms;
	ms.ms_sealed_in = sealed_in;
	ms.ms_sealed_in_len = sealed_in_len;
	ms.ms_sealed_out = sealed_out;
	ms.ms_sealed_out_len = sealed_out_len;
	ms.ms_sealed_out_size = sealed_out_size;
	ms.ms_pubkey_out = pubkey_out;
	status = sgx_ecall(eid, 0, &ocall_table_Enclave, &ms);
	if (status == SGX_SUCCESS && retval) *retval = ms.ms_retval;
	return status;
}

sgx_status_t ecall_register(sgx_enclave_id_t eid, sgx_status_t* retval, uint8_t* regcred, uint32_t regcred_len, uint8_t* sig_aa, uint32_t sig_len, uint8_t* attr_sealed, uint32_t attr_sealed_len, uint8_t* policy_sealed, uint32_t policy_sealed_len, uint32_t* attr_sealed_size, uint32_t* policy_sealed_size, uint8_t* attr_commit, uint8_t* policy_commit, uint32_t* subject_ver, uint32_t* policy_ver)
{
	sgx_status_t status;
	ms_ecall_register_t ms;
	ms.ms_regcred = regcred;
	ms.ms_regcred_len = regcred_len;
	ms.ms_sig_aa = sig_aa;
	ms.ms_sig_len = sig_len;
	ms.ms_attr_sealed = attr_sealed;
	ms.ms_attr_sealed_len = attr_sealed_len;
	ms.ms_policy_sealed = policy_sealed;
	ms.ms_policy_sealed_len = policy_sealed_len;
	ms.ms_attr_sealed_size = attr_sealed_size;
	ms.ms_policy_sealed_size = policy_sealed_size;
	ms.ms_attr_commit = attr_commit;
	ms.ms_policy_commit = policy_commit;
	ms.ms_subject_ver = subject_ver;
	ms.ms_policy_ver = policy_ver;
	status = sgx_ecall(eid, 1, &ocall_table_Enclave, &ms);
	if (status == SGX_SUCCESS && retval) *retval = ms.ms_retval;
	return status;
}

sgx_status_t ecall_evaluate(sgx_enclave_id_t eid, sgx_status_t* retval, uint8_t* req_id, uint32_t req_id_len, uint8_t* subject_uid, uint32_t subject_uid_len, uint8_t* object_uid, uint32_t object_uid_len, uint8_t* action, uint32_t action_len, uint8_t* env_json, uint32_t env_len, uint8_t* decision, uint32_t* reason_code, uint32_t* subject_ver, uint32_t* policy_ver, uint8_t* decision_hash, uint8_t* sig_tee)
{
	sgx_status_t status;
	ms_ecall_evaluate_t ms;
	ms.ms_req_id = req_id;
	ms.ms_req_id_len = req_id_len;
	ms.ms_subject_uid = subject_uid;
	ms.ms_subject_uid_len = subject_uid_len;
	ms.ms_object_uid = object_uid;
	ms.ms_object_uid_len = object_uid_len;
	ms.ms_action = action;
	ms.ms_action_len = action_len;
	ms.ms_env_json = env_json;
	ms.ms_env_len = env_len;
	ms.ms_decision = decision;
	ms.ms_reason_code = reason_code;
	ms.ms_subject_ver = subject_ver;
	ms.ms_policy_ver = policy_ver;
	ms.ms_decision_hash = decision_hash;
	ms.ms_sig_tee = sig_tee;
	status = sgx_ecall(eid, 2, &ocall_table_Enclave, &ms);
	if (status == SGX_SUCCESS && retval) *retval = ms.ms_retval;
	return status;
}

