#include "Enclave_t.h"

#include "sgx_trts.h" /* for sgx_ocalloc, sgx_is_outside_enclave */
#include "sgx_lfence.h" /* for sgx_lfence */

#include <errno.h>
#include <mbusafecrt.h> /* for memcpy_s etc */
#include <stdlib.h> /* for malloc/free etc */

#define CHECK_REF_POINTER(ptr, siz) do {	\
	if (!(ptr) || ! sgx_is_outside_enclave((ptr), (siz)))	\
		return SGX_ERROR_INVALID_PARAMETER;\
} while (0)

#define CHECK_UNIQUE_POINTER(ptr, siz) do {	\
	if ((ptr) && ! sgx_is_outside_enclave((ptr), (siz)))	\
		return SGX_ERROR_INVALID_PARAMETER;\
} while (0)

#define CHECK_ENCLAVE_POINTER(ptr, siz) do {	\
	if ((ptr) && ! sgx_is_within_enclave((ptr), (siz)))	\
		return SGX_ERROR_INVALID_PARAMETER;\
} while (0)

#define ADD_ASSIGN_OVERFLOW(a, b) (	\
	((a) += (b)) < (b)	\
)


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

static sgx_status_t SGX_CDECL sgx_ecall_get_or_create_key(void* pms)
{
	CHECK_REF_POINTER(pms, sizeof(ms_ecall_get_or_create_key_t));
	//
	// fence after pointer checks
	//
	sgx_lfence();
	ms_ecall_get_or_create_key_t* ms = SGX_CAST(ms_ecall_get_or_create_key_t*, pms);
	ms_ecall_get_or_create_key_t __in_ms;
	if (memcpy_s(&__in_ms, sizeof(ms_ecall_get_or_create_key_t), ms, sizeof(ms_ecall_get_or_create_key_t))) {
		return SGX_ERROR_UNEXPECTED;
	}
	sgx_status_t status = SGX_SUCCESS;
	uint8_t* _tmp_sealed_in = __in_ms.ms_sealed_in;
	uint32_t _tmp_sealed_in_len = __in_ms.ms_sealed_in_len;
	size_t _len_sealed_in = _tmp_sealed_in_len;
	uint8_t* _in_sealed_in = NULL;
	uint8_t* _tmp_sealed_out = __in_ms.ms_sealed_out;
	uint32_t _tmp_sealed_out_len = __in_ms.ms_sealed_out_len;
	size_t _len_sealed_out = _tmp_sealed_out_len;
	uint8_t* _in_sealed_out = NULL;
	uint32_t* _tmp_sealed_out_size = __in_ms.ms_sealed_out_size;
	size_t _len_sealed_out_size = sizeof(uint32_t);
	uint32_t* _in_sealed_out_size = NULL;
	uint8_t* _tmp_pubkey_out = __in_ms.ms_pubkey_out;
	size_t _len_pubkey_out = 64;
	uint8_t* _in_pubkey_out = NULL;
	sgx_status_t _in_retval;

	CHECK_UNIQUE_POINTER(_tmp_sealed_in, _len_sealed_in);
	CHECK_UNIQUE_POINTER(_tmp_sealed_out, _len_sealed_out);
	CHECK_UNIQUE_POINTER(_tmp_sealed_out_size, _len_sealed_out_size);
	CHECK_UNIQUE_POINTER(_tmp_pubkey_out, _len_pubkey_out);

	//
	// fence after pointer checks
	//
	sgx_lfence();

	if (_tmp_sealed_in != NULL && _len_sealed_in != 0) {
		if ( _len_sealed_in % sizeof(*_tmp_sealed_in) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		_in_sealed_in = (uint8_t*)malloc(_len_sealed_in);
		if (_in_sealed_in == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		if (memcpy_s(_in_sealed_in, _len_sealed_in, _tmp_sealed_in, _len_sealed_in)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}

	}
	if (_tmp_sealed_out != NULL && _len_sealed_out != 0) {
		if ( _len_sealed_out % sizeof(*_tmp_sealed_out) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_sealed_out = (uint8_t*)malloc(_len_sealed_out)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_sealed_out, 0, _len_sealed_out);
	}
	if (_tmp_sealed_out_size != NULL && _len_sealed_out_size != 0) {
		if ( _len_sealed_out_size % sizeof(*_tmp_sealed_out_size) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_sealed_out_size = (uint32_t*)malloc(_len_sealed_out_size)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_sealed_out_size, 0, _len_sealed_out_size);
	}
	if (_tmp_pubkey_out != NULL && _len_pubkey_out != 0) {
		if ( _len_pubkey_out % sizeof(*_tmp_pubkey_out) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_pubkey_out = (uint8_t*)malloc(_len_pubkey_out)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_pubkey_out, 0, _len_pubkey_out);
	}
	_in_retval = ecall_get_or_create_key(_in_sealed_in, _tmp_sealed_in_len, _in_sealed_out, _tmp_sealed_out_len, _in_sealed_out_size, _in_pubkey_out);
	if (memcpy_verw_s(&ms->ms_retval, sizeof(ms->ms_retval), &_in_retval, sizeof(_in_retval))) {
		status = SGX_ERROR_UNEXPECTED;
		goto err;
	}
	if (_in_sealed_out) {
		if (memcpy_verw_s(_tmp_sealed_out, _len_sealed_out, _in_sealed_out, _len_sealed_out)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_sealed_out_size) {
		if (memcpy_verw_s(_tmp_sealed_out_size, _len_sealed_out_size, _in_sealed_out_size, _len_sealed_out_size)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_pubkey_out) {
		if (memcpy_verw_s(_tmp_pubkey_out, _len_pubkey_out, _in_pubkey_out, _len_pubkey_out)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}

err:
	if (_in_sealed_in) free(_in_sealed_in);
	if (_in_sealed_out) free(_in_sealed_out);
	if (_in_sealed_out_size) free(_in_sealed_out_size);
	if (_in_pubkey_out) free(_in_pubkey_out);
	return status;
}

static sgx_status_t SGX_CDECL sgx_ecall_register(void* pms)
{
	CHECK_REF_POINTER(pms, sizeof(ms_ecall_register_t));
	//
	// fence after pointer checks
	//
	sgx_lfence();
	ms_ecall_register_t* ms = SGX_CAST(ms_ecall_register_t*, pms);
	ms_ecall_register_t __in_ms;
	if (memcpy_s(&__in_ms, sizeof(ms_ecall_register_t), ms, sizeof(ms_ecall_register_t))) {
		return SGX_ERROR_UNEXPECTED;
	}
	sgx_status_t status = SGX_SUCCESS;
	uint8_t* _tmp_regcred = __in_ms.ms_regcred;
	uint32_t _tmp_regcred_len = __in_ms.ms_regcred_len;
	size_t _len_regcred = _tmp_regcred_len;
	uint8_t* _in_regcred = NULL;
	uint8_t* _tmp_sig_aa = __in_ms.ms_sig_aa;
	uint32_t _tmp_sig_len = __in_ms.ms_sig_len;
	size_t _len_sig_aa = _tmp_sig_len;
	uint8_t* _in_sig_aa = NULL;
	uint8_t* _tmp_attr_sealed = __in_ms.ms_attr_sealed;
	uint32_t _tmp_attr_sealed_len = __in_ms.ms_attr_sealed_len;
	size_t _len_attr_sealed = _tmp_attr_sealed_len;
	uint8_t* _in_attr_sealed = NULL;
	uint8_t* _tmp_policy_sealed = __in_ms.ms_policy_sealed;
	uint32_t _tmp_policy_sealed_len = __in_ms.ms_policy_sealed_len;
	size_t _len_policy_sealed = _tmp_policy_sealed_len;
	uint8_t* _in_policy_sealed = NULL;
	uint32_t* _tmp_attr_sealed_size = __in_ms.ms_attr_sealed_size;
	size_t _len_attr_sealed_size = sizeof(uint32_t);
	uint32_t* _in_attr_sealed_size = NULL;
	uint32_t* _tmp_policy_sealed_size = __in_ms.ms_policy_sealed_size;
	size_t _len_policy_sealed_size = sizeof(uint32_t);
	uint32_t* _in_policy_sealed_size = NULL;
	uint8_t* _tmp_attr_commit = __in_ms.ms_attr_commit;
	size_t _len_attr_commit = 32;
	uint8_t* _in_attr_commit = NULL;
	uint8_t* _tmp_policy_commit = __in_ms.ms_policy_commit;
	size_t _len_policy_commit = 32;
	uint8_t* _in_policy_commit = NULL;
	uint32_t* _tmp_subject_ver = __in_ms.ms_subject_ver;
	size_t _len_subject_ver = sizeof(uint32_t);
	uint32_t* _in_subject_ver = NULL;
	uint32_t* _tmp_policy_ver = __in_ms.ms_policy_ver;
	size_t _len_policy_ver = sizeof(uint32_t);
	uint32_t* _in_policy_ver = NULL;
	sgx_status_t _in_retval;

	CHECK_UNIQUE_POINTER(_tmp_regcred, _len_regcred);
	CHECK_UNIQUE_POINTER(_tmp_sig_aa, _len_sig_aa);
	CHECK_UNIQUE_POINTER(_tmp_attr_sealed, _len_attr_sealed);
	CHECK_UNIQUE_POINTER(_tmp_policy_sealed, _len_policy_sealed);
	CHECK_UNIQUE_POINTER(_tmp_attr_sealed_size, _len_attr_sealed_size);
	CHECK_UNIQUE_POINTER(_tmp_policy_sealed_size, _len_policy_sealed_size);
	CHECK_UNIQUE_POINTER(_tmp_attr_commit, _len_attr_commit);
	CHECK_UNIQUE_POINTER(_tmp_policy_commit, _len_policy_commit);
	CHECK_UNIQUE_POINTER(_tmp_subject_ver, _len_subject_ver);
	CHECK_UNIQUE_POINTER(_tmp_policy_ver, _len_policy_ver);

	//
	// fence after pointer checks
	//
	sgx_lfence();

	if (_tmp_regcred != NULL && _len_regcred != 0) {
		if ( _len_regcred % sizeof(*_tmp_regcred) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		_in_regcred = (uint8_t*)malloc(_len_regcred);
		if (_in_regcred == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		if (memcpy_s(_in_regcred, _len_regcred, _tmp_regcred, _len_regcred)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}

	}
	if (_tmp_sig_aa != NULL && _len_sig_aa != 0) {
		if ( _len_sig_aa % sizeof(*_tmp_sig_aa) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		_in_sig_aa = (uint8_t*)malloc(_len_sig_aa);
		if (_in_sig_aa == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		if (memcpy_s(_in_sig_aa, _len_sig_aa, _tmp_sig_aa, _len_sig_aa)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}

	}
	if (_tmp_attr_sealed != NULL && _len_attr_sealed != 0) {
		if ( _len_attr_sealed % sizeof(*_tmp_attr_sealed) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_attr_sealed = (uint8_t*)malloc(_len_attr_sealed)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_attr_sealed, 0, _len_attr_sealed);
	}
	if (_tmp_policy_sealed != NULL && _len_policy_sealed != 0) {
		if ( _len_policy_sealed % sizeof(*_tmp_policy_sealed) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_policy_sealed = (uint8_t*)malloc(_len_policy_sealed)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_policy_sealed, 0, _len_policy_sealed);
	}
	if (_tmp_attr_sealed_size != NULL && _len_attr_sealed_size != 0) {
		if ( _len_attr_sealed_size % sizeof(*_tmp_attr_sealed_size) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_attr_sealed_size = (uint32_t*)malloc(_len_attr_sealed_size)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_attr_sealed_size, 0, _len_attr_sealed_size);
	}
	if (_tmp_policy_sealed_size != NULL && _len_policy_sealed_size != 0) {
		if ( _len_policy_sealed_size % sizeof(*_tmp_policy_sealed_size) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_policy_sealed_size = (uint32_t*)malloc(_len_policy_sealed_size)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_policy_sealed_size, 0, _len_policy_sealed_size);
	}
	if (_tmp_attr_commit != NULL && _len_attr_commit != 0) {
		if ( _len_attr_commit % sizeof(*_tmp_attr_commit) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_attr_commit = (uint8_t*)malloc(_len_attr_commit)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_attr_commit, 0, _len_attr_commit);
	}
	if (_tmp_policy_commit != NULL && _len_policy_commit != 0) {
		if ( _len_policy_commit % sizeof(*_tmp_policy_commit) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_policy_commit = (uint8_t*)malloc(_len_policy_commit)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_policy_commit, 0, _len_policy_commit);
	}
	if (_tmp_subject_ver != NULL && _len_subject_ver != 0) {
		if ( _len_subject_ver % sizeof(*_tmp_subject_ver) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_subject_ver = (uint32_t*)malloc(_len_subject_ver)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_subject_ver, 0, _len_subject_ver);
	}
	if (_tmp_policy_ver != NULL && _len_policy_ver != 0) {
		if ( _len_policy_ver % sizeof(*_tmp_policy_ver) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_policy_ver = (uint32_t*)malloc(_len_policy_ver)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_policy_ver, 0, _len_policy_ver);
	}
	_in_retval = ecall_register(_in_regcred, _tmp_regcred_len, _in_sig_aa, _tmp_sig_len, _in_attr_sealed, _tmp_attr_sealed_len, _in_policy_sealed, _tmp_policy_sealed_len, _in_attr_sealed_size, _in_policy_sealed_size, _in_attr_commit, _in_policy_commit, _in_subject_ver, _in_policy_ver);
	if (memcpy_verw_s(&ms->ms_retval, sizeof(ms->ms_retval), &_in_retval, sizeof(_in_retval))) {
		status = SGX_ERROR_UNEXPECTED;
		goto err;
	}
	if (_in_attr_sealed) {
		if (memcpy_verw_s(_tmp_attr_sealed, _len_attr_sealed, _in_attr_sealed, _len_attr_sealed)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_policy_sealed) {
		if (memcpy_verw_s(_tmp_policy_sealed, _len_policy_sealed, _in_policy_sealed, _len_policy_sealed)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_attr_sealed_size) {
		if (memcpy_verw_s(_tmp_attr_sealed_size, _len_attr_sealed_size, _in_attr_sealed_size, _len_attr_sealed_size)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_policy_sealed_size) {
		if (memcpy_verw_s(_tmp_policy_sealed_size, _len_policy_sealed_size, _in_policy_sealed_size, _len_policy_sealed_size)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_attr_commit) {
		if (memcpy_verw_s(_tmp_attr_commit, _len_attr_commit, _in_attr_commit, _len_attr_commit)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_policy_commit) {
		if (memcpy_verw_s(_tmp_policy_commit, _len_policy_commit, _in_policy_commit, _len_policy_commit)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_subject_ver) {
		if (memcpy_verw_s(_tmp_subject_ver, _len_subject_ver, _in_subject_ver, _len_subject_ver)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_policy_ver) {
		if (memcpy_verw_s(_tmp_policy_ver, _len_policy_ver, _in_policy_ver, _len_policy_ver)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}

err:
	if (_in_regcred) free(_in_regcred);
	if (_in_sig_aa) free(_in_sig_aa);
	if (_in_attr_sealed) free(_in_attr_sealed);
	if (_in_policy_sealed) free(_in_policy_sealed);
	if (_in_attr_sealed_size) free(_in_attr_sealed_size);
	if (_in_policy_sealed_size) free(_in_policy_sealed_size);
	if (_in_attr_commit) free(_in_attr_commit);
	if (_in_policy_commit) free(_in_policy_commit);
	if (_in_subject_ver) free(_in_subject_ver);
	if (_in_policy_ver) free(_in_policy_ver);
	return status;
}

static sgx_status_t SGX_CDECL sgx_ecall_evaluate(void* pms)
{
	CHECK_REF_POINTER(pms, sizeof(ms_ecall_evaluate_t));
	//
	// fence after pointer checks
	//
	sgx_lfence();
	ms_ecall_evaluate_t* ms = SGX_CAST(ms_ecall_evaluate_t*, pms);
	ms_ecall_evaluate_t __in_ms;
	if (memcpy_s(&__in_ms, sizeof(ms_ecall_evaluate_t), ms, sizeof(ms_ecall_evaluate_t))) {
		return SGX_ERROR_UNEXPECTED;
	}
	sgx_status_t status = SGX_SUCCESS;
	uint8_t* _tmp_req_id = __in_ms.ms_req_id;
	uint32_t _tmp_req_id_len = __in_ms.ms_req_id_len;
	size_t _len_req_id = _tmp_req_id_len;
	uint8_t* _in_req_id = NULL;
	uint8_t* _tmp_subject_uid = __in_ms.ms_subject_uid;
	uint32_t _tmp_subject_uid_len = __in_ms.ms_subject_uid_len;
	size_t _len_subject_uid = _tmp_subject_uid_len;
	uint8_t* _in_subject_uid = NULL;
	uint8_t* _tmp_object_uid = __in_ms.ms_object_uid;
	uint32_t _tmp_object_uid_len = __in_ms.ms_object_uid_len;
	size_t _len_object_uid = _tmp_object_uid_len;
	uint8_t* _in_object_uid = NULL;
	uint8_t* _tmp_action = __in_ms.ms_action;
	uint32_t _tmp_action_len = __in_ms.ms_action_len;
	size_t _len_action = _tmp_action_len;
	uint8_t* _in_action = NULL;
	uint8_t* _tmp_env_json = __in_ms.ms_env_json;
	uint32_t _tmp_env_len = __in_ms.ms_env_len;
	size_t _len_env_json = _tmp_env_len;
	uint8_t* _in_env_json = NULL;
	uint8_t* _tmp_decision = __in_ms.ms_decision;
	size_t _len_decision = sizeof(uint8_t);
	uint8_t* _in_decision = NULL;
	uint32_t* _tmp_reason_code = __in_ms.ms_reason_code;
	size_t _len_reason_code = sizeof(uint32_t);
	uint32_t* _in_reason_code = NULL;
	uint32_t* _tmp_subject_ver = __in_ms.ms_subject_ver;
	size_t _len_subject_ver = sizeof(uint32_t);
	uint32_t* _in_subject_ver = NULL;
	uint32_t* _tmp_policy_ver = __in_ms.ms_policy_ver;
	size_t _len_policy_ver = sizeof(uint32_t);
	uint32_t* _in_policy_ver = NULL;
	uint8_t* _tmp_decision_hash = __in_ms.ms_decision_hash;
	size_t _len_decision_hash = 32;
	uint8_t* _in_decision_hash = NULL;
	uint8_t* _tmp_sig_tee = __in_ms.ms_sig_tee;
	size_t _len_sig_tee = 64;
	uint8_t* _in_sig_tee = NULL;
	sgx_status_t _in_retval;

	CHECK_UNIQUE_POINTER(_tmp_req_id, _len_req_id);
	CHECK_UNIQUE_POINTER(_tmp_subject_uid, _len_subject_uid);
	CHECK_UNIQUE_POINTER(_tmp_object_uid, _len_object_uid);
	CHECK_UNIQUE_POINTER(_tmp_action, _len_action);
	CHECK_UNIQUE_POINTER(_tmp_env_json, _len_env_json);
	CHECK_UNIQUE_POINTER(_tmp_decision, _len_decision);
	CHECK_UNIQUE_POINTER(_tmp_reason_code, _len_reason_code);
	CHECK_UNIQUE_POINTER(_tmp_subject_ver, _len_subject_ver);
	CHECK_UNIQUE_POINTER(_tmp_policy_ver, _len_policy_ver);
	CHECK_UNIQUE_POINTER(_tmp_decision_hash, _len_decision_hash);
	CHECK_UNIQUE_POINTER(_tmp_sig_tee, _len_sig_tee);

	//
	// fence after pointer checks
	//
	sgx_lfence();

	if (_tmp_req_id != NULL && _len_req_id != 0) {
		if ( _len_req_id % sizeof(*_tmp_req_id) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		_in_req_id = (uint8_t*)malloc(_len_req_id);
		if (_in_req_id == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		if (memcpy_s(_in_req_id, _len_req_id, _tmp_req_id, _len_req_id)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}

	}
	if (_tmp_subject_uid != NULL && _len_subject_uid != 0) {
		if ( _len_subject_uid % sizeof(*_tmp_subject_uid) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		_in_subject_uid = (uint8_t*)malloc(_len_subject_uid);
		if (_in_subject_uid == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		if (memcpy_s(_in_subject_uid, _len_subject_uid, _tmp_subject_uid, _len_subject_uid)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}

	}
	if (_tmp_object_uid != NULL && _len_object_uid != 0) {
		if ( _len_object_uid % sizeof(*_tmp_object_uid) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		_in_object_uid = (uint8_t*)malloc(_len_object_uid);
		if (_in_object_uid == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		if (memcpy_s(_in_object_uid, _len_object_uid, _tmp_object_uid, _len_object_uid)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}

	}
	if (_tmp_action != NULL && _len_action != 0) {
		if ( _len_action % sizeof(*_tmp_action) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		_in_action = (uint8_t*)malloc(_len_action);
		if (_in_action == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		if (memcpy_s(_in_action, _len_action, _tmp_action, _len_action)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}

	}
	if (_tmp_env_json != NULL && _len_env_json != 0) {
		if ( _len_env_json % sizeof(*_tmp_env_json) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		_in_env_json = (uint8_t*)malloc(_len_env_json);
		if (_in_env_json == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		if (memcpy_s(_in_env_json, _len_env_json, _tmp_env_json, _len_env_json)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}

	}
	if (_tmp_decision != NULL && _len_decision != 0) {
		if ( _len_decision % sizeof(*_tmp_decision) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_decision = (uint8_t*)malloc(_len_decision)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_decision, 0, _len_decision);
	}
	if (_tmp_reason_code != NULL && _len_reason_code != 0) {
		if ( _len_reason_code % sizeof(*_tmp_reason_code) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_reason_code = (uint32_t*)malloc(_len_reason_code)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_reason_code, 0, _len_reason_code);
	}
	if (_tmp_subject_ver != NULL && _len_subject_ver != 0) {
		if ( _len_subject_ver % sizeof(*_tmp_subject_ver) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_subject_ver = (uint32_t*)malloc(_len_subject_ver)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_subject_ver, 0, _len_subject_ver);
	}
	if (_tmp_policy_ver != NULL && _len_policy_ver != 0) {
		if ( _len_policy_ver % sizeof(*_tmp_policy_ver) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_policy_ver = (uint32_t*)malloc(_len_policy_ver)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_policy_ver, 0, _len_policy_ver);
	}
	if (_tmp_decision_hash != NULL && _len_decision_hash != 0) {
		if ( _len_decision_hash % sizeof(*_tmp_decision_hash) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_decision_hash = (uint8_t*)malloc(_len_decision_hash)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_decision_hash, 0, _len_decision_hash);
	}
	if (_tmp_sig_tee != NULL && _len_sig_tee != 0) {
		if ( _len_sig_tee % sizeof(*_tmp_sig_tee) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_sig_tee = (uint8_t*)malloc(_len_sig_tee)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_sig_tee, 0, _len_sig_tee);
	}
	_in_retval = ecall_evaluate(_in_req_id, _tmp_req_id_len, _in_subject_uid, _tmp_subject_uid_len, _in_object_uid, _tmp_object_uid_len, _in_action, _tmp_action_len, _in_env_json, _tmp_env_len, _in_decision, _in_reason_code, _in_subject_ver, _in_policy_ver, _in_decision_hash, _in_sig_tee);
	if (memcpy_verw_s(&ms->ms_retval, sizeof(ms->ms_retval), &_in_retval, sizeof(_in_retval))) {
		status = SGX_ERROR_UNEXPECTED;
		goto err;
	}
	if (_in_decision) {
		if (memcpy_verw_s(_tmp_decision, _len_decision, _in_decision, _len_decision)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_reason_code) {
		if (memcpy_verw_s(_tmp_reason_code, _len_reason_code, _in_reason_code, _len_reason_code)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_subject_ver) {
		if (memcpy_verw_s(_tmp_subject_ver, _len_subject_ver, _in_subject_ver, _len_subject_ver)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_policy_ver) {
		if (memcpy_verw_s(_tmp_policy_ver, _len_policy_ver, _in_policy_ver, _len_policy_ver)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_decision_hash) {
		if (memcpy_verw_s(_tmp_decision_hash, _len_decision_hash, _in_decision_hash, _len_decision_hash)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_sig_tee) {
		if (memcpy_verw_s(_tmp_sig_tee, _len_sig_tee, _in_sig_tee, _len_sig_tee)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}

err:
	if (_in_req_id) free(_in_req_id);
	if (_in_subject_uid) free(_in_subject_uid);
	if (_in_object_uid) free(_in_object_uid);
	if (_in_action) free(_in_action);
	if (_in_env_json) free(_in_env_json);
	if (_in_decision) free(_in_decision);
	if (_in_reason_code) free(_in_reason_code);
	if (_in_subject_ver) free(_in_subject_ver);
	if (_in_policy_ver) free(_in_policy_ver);
	if (_in_decision_hash) free(_in_decision_hash);
	if (_in_sig_tee) free(_in_sig_tee);
	return status;
}

SGX_EXTERNC const struct {
	size_t nr_ecall;
	struct {void* ecall_addr; uint8_t is_priv; uint8_t is_switchless;} ecall_table[3];
} g_ecall_table = {
	3,
	{
		{(void*)(uintptr_t)sgx_ecall_get_or_create_key, 0, 0},
		{(void*)(uintptr_t)sgx_ecall_register, 0, 0},
		{(void*)(uintptr_t)sgx_ecall_evaluate, 0, 0},
	}
};

SGX_EXTERNC const struct {
	size_t nr_ocall;
	uint8_t entry_table[6][3];
} g_dyn_entry_table = {
	6,
	{
		{0, 0, 0, },
		{0, 0, 0, },
		{0, 0, 0, },
		{0, 0, 0, },
		{0, 0, 0, },
		{0, 0, 0, },
	}
};


sgx_status_t SGX_CDECL ocall_print(const char* str)
{
	sgx_status_t status = SGX_SUCCESS;
	size_t _len_str = str ? strlen(str) + 1 : 0;

	ms_ocall_print_t* ms = NULL;
	size_t ocalloc_size = sizeof(ms_ocall_print_t);
	void *__tmp = NULL;


	CHECK_ENCLAVE_POINTER(str, _len_str);

	if (ADD_ASSIGN_OVERFLOW(ocalloc_size, (str != NULL) ? _len_str : 0))
		return SGX_ERROR_INVALID_PARAMETER;

	__tmp = sgx_ocalloc(ocalloc_size);
	if (__tmp == NULL) {
		sgx_ocfree();
		return SGX_ERROR_UNEXPECTED;
	}
	ms = (ms_ocall_print_t*)__tmp;
	__tmp = (void *)((size_t)__tmp + sizeof(ms_ocall_print_t));
	ocalloc_size -= sizeof(ms_ocall_print_t);

	if (str != NULL) {
		if (memcpy_verw_s(&ms->ms_str, sizeof(const char*), &__tmp, sizeof(const char*))) {
			sgx_ocfree();
			return SGX_ERROR_UNEXPECTED;
		}
		if (_len_str % sizeof(*str) != 0) {
			sgx_ocfree();
			return SGX_ERROR_INVALID_PARAMETER;
		}
		if (memcpy_verw_s(__tmp, ocalloc_size, str, _len_str)) {
			sgx_ocfree();
			return SGX_ERROR_UNEXPECTED;
		}
		__tmp = (void *)((size_t)__tmp + _len_str);
		ocalloc_size -= _len_str;
	} else {
		ms->ms_str = NULL;
	}

	status = sgx_ocall(0, ms);

	if (status == SGX_SUCCESS) {
	}
	sgx_ocfree();
	return status;
}

sgx_status_t SGX_CDECL sgx_oc_cpuidex(int cpuinfo[4], int leaf, int subleaf)
{
	sgx_status_t status = SGX_SUCCESS;
	size_t _len_cpuinfo = 4 * sizeof(int);

	ms_sgx_oc_cpuidex_t* ms = NULL;
	size_t ocalloc_size = sizeof(ms_sgx_oc_cpuidex_t);
	void *__tmp = NULL;

	void *__tmp_cpuinfo = NULL;

	CHECK_ENCLAVE_POINTER(cpuinfo, _len_cpuinfo);

	if (ADD_ASSIGN_OVERFLOW(ocalloc_size, (cpuinfo != NULL) ? _len_cpuinfo : 0))
		return SGX_ERROR_INVALID_PARAMETER;

	__tmp = sgx_ocalloc(ocalloc_size);
	if (__tmp == NULL) {
		sgx_ocfree();
		return SGX_ERROR_UNEXPECTED;
	}
	ms = (ms_sgx_oc_cpuidex_t*)__tmp;
	__tmp = (void *)((size_t)__tmp + sizeof(ms_sgx_oc_cpuidex_t));
	ocalloc_size -= sizeof(ms_sgx_oc_cpuidex_t);

	if (cpuinfo != NULL) {
		if (memcpy_verw_s(&ms->ms_cpuinfo, sizeof(int*), &__tmp, sizeof(int*))) {
			sgx_ocfree();
			return SGX_ERROR_UNEXPECTED;
		}
		__tmp_cpuinfo = __tmp;
		if (_len_cpuinfo % sizeof(*cpuinfo) != 0) {
			sgx_ocfree();
			return SGX_ERROR_INVALID_PARAMETER;
		}
		memset_verw(__tmp_cpuinfo, 0, _len_cpuinfo);
		__tmp = (void *)((size_t)__tmp + _len_cpuinfo);
		ocalloc_size -= _len_cpuinfo;
	} else {
		ms->ms_cpuinfo = NULL;
	}

	if (memcpy_verw_s(&ms->ms_leaf, sizeof(ms->ms_leaf), &leaf, sizeof(leaf))) {
		sgx_ocfree();
		return SGX_ERROR_UNEXPECTED;
	}

	if (memcpy_verw_s(&ms->ms_subleaf, sizeof(ms->ms_subleaf), &subleaf, sizeof(subleaf))) {
		sgx_ocfree();
		return SGX_ERROR_UNEXPECTED;
	}

	status = sgx_ocall(1, ms);

	if (status == SGX_SUCCESS) {
		if (cpuinfo) {
			if (memcpy_s((void*)cpuinfo, _len_cpuinfo, __tmp_cpuinfo, _len_cpuinfo)) {
				sgx_ocfree();
				return SGX_ERROR_UNEXPECTED;
			}
		}
	}
	sgx_ocfree();
	return status;
}

sgx_status_t SGX_CDECL sgx_thread_wait_untrusted_event_ocall(int* retval, const void* self)
{
	sgx_status_t status = SGX_SUCCESS;

	ms_sgx_thread_wait_untrusted_event_ocall_t* ms = NULL;
	size_t ocalloc_size = sizeof(ms_sgx_thread_wait_untrusted_event_ocall_t);
	void *__tmp = NULL;


	__tmp = sgx_ocalloc(ocalloc_size);
	if (__tmp == NULL) {
		sgx_ocfree();
		return SGX_ERROR_UNEXPECTED;
	}
	ms = (ms_sgx_thread_wait_untrusted_event_ocall_t*)__tmp;
	__tmp = (void *)((size_t)__tmp + sizeof(ms_sgx_thread_wait_untrusted_event_ocall_t));
	ocalloc_size -= sizeof(ms_sgx_thread_wait_untrusted_event_ocall_t);

	if (memcpy_verw_s(&ms->ms_self, sizeof(ms->ms_self), &self, sizeof(self))) {
		sgx_ocfree();
		return SGX_ERROR_UNEXPECTED;
	}

	status = sgx_ocall(2, ms);

	if (status == SGX_SUCCESS) {
		if (retval) {
			if (memcpy_s((void*)retval, sizeof(*retval), &ms->ms_retval, sizeof(ms->ms_retval))) {
				sgx_ocfree();
				return SGX_ERROR_UNEXPECTED;
			}
		}
	}
	sgx_ocfree();
	return status;
}

sgx_status_t SGX_CDECL sgx_thread_set_untrusted_event_ocall(int* retval, const void* waiter)
{
	sgx_status_t status = SGX_SUCCESS;

	ms_sgx_thread_set_untrusted_event_ocall_t* ms = NULL;
	size_t ocalloc_size = sizeof(ms_sgx_thread_set_untrusted_event_ocall_t);
	void *__tmp = NULL;


	__tmp = sgx_ocalloc(ocalloc_size);
	if (__tmp == NULL) {
		sgx_ocfree();
		return SGX_ERROR_UNEXPECTED;
	}
	ms = (ms_sgx_thread_set_untrusted_event_ocall_t*)__tmp;
	__tmp = (void *)((size_t)__tmp + sizeof(ms_sgx_thread_set_untrusted_event_ocall_t));
	ocalloc_size -= sizeof(ms_sgx_thread_set_untrusted_event_ocall_t);

	if (memcpy_verw_s(&ms->ms_waiter, sizeof(ms->ms_waiter), &waiter, sizeof(waiter))) {
		sgx_ocfree();
		return SGX_ERROR_UNEXPECTED;
	}

	status = sgx_ocall(3, ms);

	if (status == SGX_SUCCESS) {
		if (retval) {
			if (memcpy_s((void*)retval, sizeof(*retval), &ms->ms_retval, sizeof(ms->ms_retval))) {
				sgx_ocfree();
				return SGX_ERROR_UNEXPECTED;
			}
		}
	}
	sgx_ocfree();
	return status;
}

sgx_status_t SGX_CDECL sgx_thread_setwait_untrusted_events_ocall(int* retval, const void* waiter, const void* self)
{
	sgx_status_t status = SGX_SUCCESS;

	ms_sgx_thread_setwait_untrusted_events_ocall_t* ms = NULL;
	size_t ocalloc_size = sizeof(ms_sgx_thread_setwait_untrusted_events_ocall_t);
	void *__tmp = NULL;


	__tmp = sgx_ocalloc(ocalloc_size);
	if (__tmp == NULL) {
		sgx_ocfree();
		return SGX_ERROR_UNEXPECTED;
	}
	ms = (ms_sgx_thread_setwait_untrusted_events_ocall_t*)__tmp;
	__tmp = (void *)((size_t)__tmp + sizeof(ms_sgx_thread_setwait_untrusted_events_ocall_t));
	ocalloc_size -= sizeof(ms_sgx_thread_setwait_untrusted_events_ocall_t);

	if (memcpy_verw_s(&ms->ms_waiter, sizeof(ms->ms_waiter), &waiter, sizeof(waiter))) {
		sgx_ocfree();
		return SGX_ERROR_UNEXPECTED;
	}

	if (memcpy_verw_s(&ms->ms_self, sizeof(ms->ms_self), &self, sizeof(self))) {
		sgx_ocfree();
		return SGX_ERROR_UNEXPECTED;
	}

	status = sgx_ocall(4, ms);

	if (status == SGX_SUCCESS) {
		if (retval) {
			if (memcpy_s((void*)retval, sizeof(*retval), &ms->ms_retval, sizeof(ms->ms_retval))) {
				sgx_ocfree();
				return SGX_ERROR_UNEXPECTED;
			}
		}
	}
	sgx_ocfree();
	return status;
}

sgx_status_t SGX_CDECL sgx_thread_set_multiple_untrusted_events_ocall(int* retval, const void** waiters, size_t total)
{
	sgx_status_t status = SGX_SUCCESS;
	size_t _len_waiters = total * sizeof(void*);

	ms_sgx_thread_set_multiple_untrusted_events_ocall_t* ms = NULL;
	size_t ocalloc_size = sizeof(ms_sgx_thread_set_multiple_untrusted_events_ocall_t);
	void *__tmp = NULL;


	CHECK_ENCLAVE_POINTER(waiters, _len_waiters);

	if (ADD_ASSIGN_OVERFLOW(ocalloc_size, (waiters != NULL) ? _len_waiters : 0))
		return SGX_ERROR_INVALID_PARAMETER;

	__tmp = sgx_ocalloc(ocalloc_size);
	if (__tmp == NULL) {
		sgx_ocfree();
		return SGX_ERROR_UNEXPECTED;
	}
	ms = (ms_sgx_thread_set_multiple_untrusted_events_ocall_t*)__tmp;
	__tmp = (void *)((size_t)__tmp + sizeof(ms_sgx_thread_set_multiple_untrusted_events_ocall_t));
	ocalloc_size -= sizeof(ms_sgx_thread_set_multiple_untrusted_events_ocall_t);

	if (waiters != NULL) {
		if (memcpy_verw_s(&ms->ms_waiters, sizeof(const void**), &__tmp, sizeof(const void**))) {
			sgx_ocfree();
			return SGX_ERROR_UNEXPECTED;
		}
		if (_len_waiters % sizeof(*waiters) != 0) {
			sgx_ocfree();
			return SGX_ERROR_INVALID_PARAMETER;
		}
		if (memcpy_verw_s(__tmp, ocalloc_size, waiters, _len_waiters)) {
			sgx_ocfree();
			return SGX_ERROR_UNEXPECTED;
		}
		__tmp = (void *)((size_t)__tmp + _len_waiters);
		ocalloc_size -= _len_waiters;
	} else {
		ms->ms_waiters = NULL;
	}

	if (memcpy_verw_s(&ms->ms_total, sizeof(ms->ms_total), &total, sizeof(total))) {
		sgx_ocfree();
		return SGX_ERROR_UNEXPECTED;
	}

	status = sgx_ocall(5, ms);

	if (status == SGX_SUCCESS) {
		if (retval) {
			if (memcpy_s((void*)retval, sizeof(*retval), &ms->ms_retval, sizeof(ms->ms_retval))) {
				sgx_ocfree();
				return SGX_ERROR_UNEXPECTED;
			}
		}
	}
	sgx_ocfree();
	return status;
}

