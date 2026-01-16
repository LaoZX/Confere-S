#include "Enclave_t.h"

#include <string.h>

#include <string>
#include <vector>

#include "sgx_tcrypto.h"
#include "sgx_tseal.h"

namespace {

struct KeyPairBlob {
    sgx_ec256_private_t priv;
    sgx_ec256_public_t pub;
};

static bool g_key_loaded = false;
static sgx_ec256_private_t g_priv;
static sgx_ec256_public_t g_pub;
static bool g_policies_loaded = false;
static std::string g_policies_json;
static const uint32_t kMaxPoliciesSize = 262144;

void compute_sha256(const uint8_t* data, uint32_t len, uint8_t out[32]) {
    sgx_sha256_hash_t hash = {0};
    sgx_sha_state_handle_t ctx = nullptr;
    if (sgx_sha256_init(&ctx) != SGX_SUCCESS) {
        memset(out, 0, 32);
        return;
    }
    sgx_sha256_update(data, len, ctx);
    sgx_sha256_get_hash(ctx, &hash);
    sgx_sha256_close(ctx);
    memcpy(out, hash, 32);
}

bool is_space(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}

size_t skip_ws(const std::string& s, size_t pos) {
    while (pos < s.size() && is_space(s[pos])) {
        pos++;
    }
    return pos;
}

std::string find_json_string(const std::string& json, const std::string& key) {
    std::string pattern = "\"" + key + "\"";
    size_t pos = json.find(pattern);
    if (pos == std::string::npos) return "";
    pos = json.find(':', pos + pattern.size());
    if (pos == std::string::npos) return "";
    pos = json.find('"', pos);
    if (pos == std::string::npos) return "";
    size_t end = json.find('"', pos + 1);
    if (end == std::string::npos) return "";
    return json.substr(pos + 1, end - pos - 1);
}

std::string find_json_object(const std::string& json, const std::string& key) {
    std::string pattern = "\"" + key + "\"";
    size_t pos = json.find(pattern);
    if (pos == std::string::npos) return "";
    pos = json.find('{', pos + pattern.size());
    if (pos == std::string::npos) return "";
    int depth = 0;
    for (size_t i = pos; i < json.size(); ++i) {
        if (json[i] == '{') depth++;
        if (json[i] == '}') depth--;
        if (depth == 0) {
            return json.substr(pos, i - pos + 1);
        }
    }
    return "";
}

std::string trim_copy(const std::string& value) {
    size_t start = 0;
    while (start < value.size() && is_space(value[start])) {
        start++;
    }
    size_t end = value.size();
    while (end > start && is_space(value[end - 1])) {
        end--;
    }
    return value.substr(start, end - start);
}

size_t find_matching_bracket(const std::string& json, size_t start, char open, char close) {
    int depth = 0;
    for (size_t i = start; i < json.size(); ++i) {
        if (json[i] == open) depth++;
        if (json[i] == close) depth--;
        if (depth == 0) {
            return i;
        }
    }
    return std::string::npos;
}

std::string find_json_value_raw(const std::string& json, const std::string& key) {
    std::string pattern = "\"" + key + "\"";
    size_t pos = json.find(pattern);
    if (pos == std::string::npos) return "";
    pos = json.find(':', pos + pattern.size());
    if (pos == std::string::npos) return "";
    pos = skip_ws(json, pos + 1);
    if (pos >= json.size()) return "";
    if (json[pos] == '"') {
        size_t end = json.find('"', pos + 1);
        if (end == std::string::npos) return "";
        return json.substr(pos + 1, end - pos - 1);
    }
    if (json[pos] == '[') {
        size_t end = find_matching_bracket(json, pos, '[', ']');
        if (end == std::string::npos) return "";
        return json.substr(pos, end - pos + 1);
    }
    size_t end = pos;
    while (end < json.size() && json[end] != ',' && json[end] != '}' && json[end] != ']') {
        end++;
    }
    return trim_copy(json.substr(pos, end - pos));
}

std::vector<std::string> parse_array_values(const std::string& array) {
    std::vector<std::string> out;
    if (array.size() < 2 || array.front() != '[' || array.back() != ']') {
        return out;
    }
    bool in_quotes = false;
    std::string current;
    for (size_t i = 1; i + 1 < array.size(); ++i) {
        char c = array[i];
        if (c == '"' && (i == 1 || array[i - 1] != '\\')) {
            in_quotes = !in_quotes;
            continue;
        }
        if (!in_quotes && c == ',') {
            size_t start = 0;
            while (start < current.size() && is_space(current[start])) {
                start++;
            }
            size_t end = current.size();
            while (end > start && is_space(current[end - 1])) {
                end--;
            }
            if (end > start) {
                out.push_back(current.substr(start, end - start));
            }
            current.clear();
            continue;
        }
        current.push_back(c);
    }
    if (!current.empty()) {
        size_t start = 0;
        while (start < current.size() && is_space(current[start])) {
            start++;
        }
        size_t end = current.size();
        while (end > start && is_space(current[end - 1])) {
            end--;
        }
        if (end > start) {
            out.push_back(current.substr(start, end - start));
        }
    }
    return out;
}

std::string find_policy_object(const std::string& policies, const std::string& policy_id) {
    std::string needle = "\"policyId\"";
    size_t pos = policies.find(needle);
    while (pos != std::string::npos) {
        std::string candidate = find_json_string(policies.substr(pos), "policyId");
        if (candidate == policy_id) {
            size_t obj_start = policies.rfind('{', pos);
            if (obj_start == std::string::npos) return "";
            size_t obj_end = find_matching_bracket(policies, obj_start, '{', '}');
            if (obj_end == std::string::npos) return "";
            return policies.substr(obj_start, obj_end - obj_start + 1);
        }
        pos = policies.find(needle, pos + needle.size());
    }
    return "";
}

std::string find_first_rule_object(const std::string& policy_obj) {
    std::string pattern = "\"rules\"";
    size_t pos = policy_obj.find(pattern);
    if (pos == std::string::npos) return "";
    pos = policy_obj.find('[', pos + pattern.size());
    if (pos == std::string::npos) return "";
    pos = policy_obj.find('{', pos + 1);
    if (pos == std::string::npos) return "";
    size_t end = find_matching_bracket(policy_obj, pos, '{', '}');
    if (end == std::string::npos) return "";
    return policy_obj.substr(pos, end - pos + 1);
}

std::vector<std::string> find_clause_objects(const std::string& rule_obj) {
    std::vector<std::string> clauses;
    std::string pattern = "\"clauses\"";
    size_t pos = rule_obj.find(pattern);
    if (pos == std::string::npos) return clauses;
    pos = rule_obj.find('[', pos + pattern.size());
    if (pos == std::string::npos) return clauses;
    size_t end = find_matching_bracket(rule_obj, pos, '[', ']');
    if (end == std::string::npos) return clauses;
    size_t i = pos + 1;
    while (i < end) {
        if (rule_obj[i] == '{') {
            size_t obj_end = find_matching_bracket(rule_obj, i, '{', '}');
            if (obj_end == std::string::npos || obj_end > end) break;
            clauses.push_back(rule_obj.substr(i, obj_end - i + 1));
            i = obj_end + 1;
        } else {
            i++;
        }
    }
    return clauses;
}

std::string get_json_scalar(const std::string& json, const std::string& key) {
    std::string value = find_json_string(json, key);
    if (!value.empty()) {
        return value;
    }
    value = find_json_value_raw(json, key);
    if (!value.empty()) {
        return value;
    }
    return "";
}

std::string resolve_field_value(const std::string& field,
                                const std::string& subject_json,
                                const std::string& object_json,
                                const std::string& env_json,
                                const std::string& action_name) {
    if (field == "action") {
        return action_name;
    }
    const std::string subject_prefix = "subject.";
    const std::string object_prefix = "object.";
    const std::string env_prefix = "env.";
    if (field.compare(0, subject_prefix.size(), subject_prefix) == 0) {
        return get_json_scalar(subject_json, field.substr(subject_prefix.size()));
    }
    if (field.compare(0, object_prefix.size(), object_prefix) == 0) {
        return get_json_scalar(object_json, field.substr(object_prefix.size()));
    }
    if (field.compare(0, env_prefix.size(), env_prefix) == 0) {
        return get_json_scalar(env_json, field.substr(env_prefix.size()));
    }
    return "";
}

bool eval_clause(const std::string& clause,
                 const std::string& subject_json,
                 const std::string& object_json,
                 const std::string& env_json,
                 const std::string& action_name) {
    std::string field = find_json_string(clause, "field");
    std::string op = find_json_string(clause, "op");
    std::string value_raw = find_json_value_raw(clause, "value");
    if (field.empty() || op.empty() || value_raw.empty()) {
        return false;
    }
    std::string left = resolve_field_value(field, subject_json, object_json, env_json, action_name);
    if (op == "EQ") {
        return left == value_raw;
    }
    if (op == "REF_EQ") {
        std::string right = resolve_field_value(value_raw, subject_json, object_json, env_json, action_name);
        return !right.empty() && left == right;
    }
    if (op == "IN") {
        if (!value_raw.empty() && value_raw.front() == '[') {
            std::vector<std::string> values = parse_array_values(value_raw);
            for (const auto& item : values) {
                if (left == item) {
                    return true;
                }
            }
            return false;
        }
        return left == value_raw;
    }
    return false;
}

bool evaluate_policy(const std::string& policy_id,
                     const std::string& subject_json,
                     const std::string& object_json,
                     const std::string& env_json,
                     const std::string& action_name,
                     uint32_t* reason_code) {
    if (!g_policies_loaded || g_policies_json.empty()) {
        if (reason_code) *reason_code = 2;
        return false;
    }
    std::string policy_obj = find_policy_object(g_policies_json, policy_id);
    if (policy_obj.empty()) {
        if (reason_code) *reason_code = 2;
        return false;
    }
    std::string rule_obj = find_first_rule_object(policy_obj);
    if (rule_obj.empty()) {
        if (reason_code) *reason_code = 3;
        return false;
    }
    std::vector<std::string> clauses = find_clause_objects(rule_obj);
    if (clauses.empty()) {
        if (reason_code) *reason_code = 3;
        return false;
    }
    for (const auto& clause : clauses) {
        if (!eval_clause(clause, subject_json, object_json, env_json, action_name)) {
            if (reason_code) *reason_code = 1;
            return false;
        }
    }
    if (reason_code) *reason_code = 0;
    return true;
}

sgx_status_t unseal_blob(const uint8_t* sealed_in, uint32_t sealed_in_len, std::string& out) {
    if (!sealed_in || sealed_in_len == 0) {
        return SGX_ERROR_INVALID_PARAMETER;
    }
    uint32_t unsealed_len = sgx_get_encrypt_txt_len(reinterpret_cast<const sgx_sealed_data_t*>(sealed_in));
    if (unsealed_len == UINT32_MAX || unsealed_len == 0) {
        return SGX_ERROR_INVALID_PARAMETER;
    }
    std::string buffer;
    buffer.resize(unsealed_len);
    sgx_status_t ret = sgx_unseal_data(reinterpret_cast<const sgx_sealed_data_t*>(sealed_in),
                                       nullptr,
                                       0,
                                       reinterpret_cast<uint8_t*>(&buffer[0]),
                                       &unsealed_len);
    if (ret != SGX_SUCCESS) {
        return ret;
    }
    buffer.resize(unsealed_len);
    out.swap(buffer);
    return SGX_SUCCESS;
}

sgx_status_t seal_keypair(const KeyPairBlob& blob, uint8_t* sealed_out, uint32_t sealed_out_len) {
    uint32_t sealed_size = sgx_calc_sealed_data_size(0, sizeof(KeyPairBlob));
    if (sealed_size == UINT32_MAX || sealed_size > sealed_out_len) {
        return SGX_ERROR_INVALID_PARAMETER;
    }
    return sgx_seal_data(0, nullptr, sizeof(KeyPairBlob),
                         reinterpret_cast<const uint8_t*>(&blob),
                         sealed_size,
                         reinterpret_cast<sgx_sealed_data_t*>(sealed_out));
}

sgx_status_t unseal_keypair(const uint8_t* sealed_in, uint32_t sealed_in_len, KeyPairBlob& out_blob) {
    uint32_t unsealed_len = sgx_get_encrypt_txt_len(reinterpret_cast<const sgx_sealed_data_t*>(sealed_in));
    if (unsealed_len != sizeof(KeyPairBlob)) {
        return SGX_ERROR_INVALID_PARAMETER;
    }
    return sgx_unseal_data(reinterpret_cast<const sgx_sealed_data_t*>(sealed_in),
                           nullptr,
                           0,
                           reinterpret_cast<uint8_t*>(&out_blob),
                           &unsealed_len);
}

sgx_status_t ensure_key_loaded(const uint8_t* sealed_in, uint32_t sealed_in_len,
                               uint8_t* sealed_out, uint32_t sealed_out_len,
                               uint32_t* sealed_out_size, uint8_t* pubkey_out) {
    sgx_status_t ret = SGX_SUCCESS;
    if (!g_key_loaded) {
        if (sealed_in && sealed_in_len > 0) {
            KeyPairBlob blob{};
            ret = unseal_keypair(sealed_in, sealed_in_len, blob);
            if (ret != SGX_SUCCESS) {
                return ret;
            }
            g_priv = blob.priv;
            g_pub = blob.pub;
            g_key_loaded = true;
        } else {
            sgx_ecc_state_handle_t ecc = nullptr;
            ret = sgx_ecc256_open_context(&ecc);
            if (ret != SGX_SUCCESS) {
                return ret;
            }
            ret = sgx_ecc256_create_key_pair(&g_priv, &g_pub, ecc);
            sgx_ecc256_close_context(ecc);
            if (ret != SGX_SUCCESS) {
                return ret;
            }
            g_key_loaded = true;
            KeyPairBlob blob{g_priv, g_pub};
            uint32_t sealed_size = sgx_calc_sealed_data_size(0, sizeof(KeyPairBlob));
            if (sealed_size == UINT32_MAX || sealed_size > sealed_out_len) {
                return SGX_ERROR_INVALID_PARAMETER;
            }
            ret = seal_keypair(blob, sealed_out, sealed_out_len);
            if (ret != SGX_SUCCESS) {
                return ret;
            }
            *sealed_out_size = sealed_size;
        }
    }
    memcpy(pubkey_out, &g_pub, sizeof(g_pub));
    return SGX_SUCCESS;
}

} // namespace

sgx_status_t ecall_get_or_create_key(uint8_t* sealed_in, uint32_t sealed_in_len,
                                     uint8_t* sealed_out, uint32_t sealed_out_len,
                                     uint32_t* sealed_out_size,
                                     uint8_t* pubkey_out) {
    return ensure_key_loaded(sealed_in, sealed_in_len, sealed_out, sealed_out_len, sealed_out_size, pubkey_out);
}

sgx_status_t ecall_load_policies(uint8_t* policies, uint32_t policies_len) {
    if (!policies || policies_len == 0 || policies_len > kMaxPoliciesSize) {
        return SGX_ERROR_INVALID_PARAMETER;
    }
    g_policies_json.assign(reinterpret_cast<char*>(policies), policies_len);
    g_policies_loaded = true;
    return SGX_SUCCESS;
}

sgx_status_t ecall_register(uint8_t* regcred, uint32_t regcred_len,
                            uint8_t* sig_aa, uint32_t sig_len,
                            uint8_t* attr_sealed, uint32_t attr_sealed_len,
                            uint8_t* policy_sealed, uint32_t policy_sealed_len,
                            uint32_t* attr_sealed_size,
                            uint32_t* policy_sealed_size,
                            uint8_t* attr_commit, uint8_t* policy_commit,
                            uint32_t* subject_ver, uint32_t* policy_ver) {
    (void)sig_aa;
    (void)sig_len;

    if (!regcred || regcred_len == 0 || !attr_sealed || !policy_sealed) {
        return SGX_ERROR_INVALID_PARAMETER;
    }

    uint8_t attr_input_prefix[] = {'a', 't', 't', 'r'};
    uint8_t policy_input_prefix[] = {'p', 'o', 'l', 'i', 'c', 'y'};

    uint8_t buf[4096] = {0};
    if (regcred_len + sizeof(attr_input_prefix) > sizeof(buf)) {
        return SGX_ERROR_INVALID_PARAMETER;
    }
    memcpy(buf, attr_input_prefix, sizeof(attr_input_prefix));
    memcpy(buf + sizeof(attr_input_prefix), regcred, regcred_len);
    compute_sha256(buf, regcred_len + sizeof(attr_input_prefix), attr_commit);

    if (regcred_len + sizeof(policy_input_prefix) > sizeof(buf)) {
        return SGX_ERROR_INVALID_PARAMETER;
    }
    memcpy(buf, policy_input_prefix, sizeof(policy_input_prefix));
    memcpy(buf + sizeof(policy_input_prefix), regcred, regcred_len);
    compute_sha256(buf, regcred_len + sizeof(policy_input_prefix), policy_commit);

    uint32_t sealed_size = sgx_calc_sealed_data_size(0, regcred_len);
    if (sealed_size == UINT32_MAX || sealed_size > attr_sealed_len || sealed_size > policy_sealed_len) {
        return SGX_ERROR_INVALID_PARAMETER;
    }

    sgx_status_t ret = sgx_seal_data(0, nullptr, regcred_len,
                                     regcred,
                                     sealed_size,
                                     reinterpret_cast<sgx_sealed_data_t*>(attr_sealed));
    if (ret != SGX_SUCCESS) {
        return ret;
    }
    ret = sgx_seal_data(0, nullptr, regcred_len,
                        regcred,
                        sealed_size,
                        reinterpret_cast<sgx_sealed_data_t*>(policy_sealed));
    if (ret != SGX_SUCCESS) {
        return ret;
    }

    *attr_sealed_size = sealed_size;
    *policy_sealed_size = sealed_size;
    *subject_ver = 1;
    *policy_ver = 1;
    return SGX_SUCCESS;
}

sgx_status_t ecall_evaluate(uint8_t* req_id, uint32_t req_id_len,
                            uint8_t* subject_uid, uint32_t subject_uid_len,
                            uint8_t* object_uid, uint32_t object_uid_len,
                            uint8_t* action, uint32_t action_len,
                            uint8_t* action_name, uint32_t action_name_len,
                            uint8_t* env_json, uint32_t env_len,
                            uint8_t* subject_sealed, uint32_t subject_sealed_len,
                            uint8_t* object_sealed, uint32_t object_sealed_len,
                            uint8_t* decision, uint32_t* reason_code,
                            uint32_t* subject_ver, uint32_t* policy_ver,
                            uint8_t* decision_hash, uint8_t* sig_tee) {
    if (!g_key_loaded) {
        return SGX_ERROR_INVALID_STATE;
    }

    std::string subject_regcred;
    std::string object_regcred;
    sgx_status_t ret = unseal_blob(subject_sealed, subject_sealed_len, subject_regcred);
    if (ret != SGX_SUCCESS) {
        return ret;
    }
    ret = unseal_blob(object_sealed, object_sealed_len, object_regcred);
    if (ret != SGX_SUCCESS) {
        return ret;
    }

    std::string subject_attrs = find_json_object(subject_regcred, "attrs_subject");
    std::string object_attrs = find_json_object(object_regcred, "attrs_object");
    std::string policy_id = find_json_string(subject_regcred, "policyRef");
    if (policy_id.empty()) {
        policy_id = find_json_string(subject_regcred, "policyId");
    }
    std::string action_name_str;
    if (action_name && action_name_len > 0) {
        action_name_str.assign(reinterpret_cast<char*>(action_name), action_name_len);
    }
    std::string env_str;
    if (env_json && env_len > 0) {
        env_str.assign(reinterpret_cast<char*>(env_json), env_len);
    }

    uint32_t eval_reason = 0;
    bool permit = false;
    if (!subject_attrs.empty() && !object_attrs.empty() && !policy_id.empty()) {
        permit = evaluate_policy(policy_id, subject_attrs, object_attrs, env_str, action_name_str, &eval_reason);
    } else {
        eval_reason = 3;
    }

    *decision = permit ? 1 : 0;
    *reason_code = eval_reason;
    *subject_ver = 1;
    *policy_ver = 1;

    uint8_t buf[4096] = {0};
    uint32_t offset = 0;
    auto append = [&](const uint8_t* data, uint32_t len) {
        if (offset + len > sizeof(buf)) {
            return false;
        }
        memcpy(buf + offset, data, len);
        offset += len;
        return true;
    };
    if (!append(req_id, req_id_len) ||
        !append(subject_uid, subject_uid_len) ||
        !append(object_uid, object_uid_len) ||
        !append(action, action_len) ||
        !append(env_json, env_len)) {
        return SGX_ERROR_INVALID_PARAMETER;
    }
    compute_sha256(buf, offset, decision_hash);

    sgx_ecc_state_handle_t ecc = nullptr;
    ret = sgx_ecc256_open_context(&ecc);
    if (ret != SGX_SUCCESS) {
        return ret;
    }
    sgx_ec256_signature_t sig = {{0}, {0}};
    ret = sgx_ecdsa_sign(decision_hash, 32, &g_priv, &sig, ecc);
    sgx_ecc256_close_context(ecc);
    if (ret != SGX_SUCCESS) {
        return ret;
    }

    memcpy(sig_tee, &sig, sizeof(sig));
    return SGX_SUCCESS;
}
