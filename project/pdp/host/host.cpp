#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include <sodium.h>

#include "Enclave_u.h"
#include "sgx_urts.h"

#include "third_party/httplib.h"

static const char* kEnclavePath = "/home/ubuntu/project/pdp/enclave/Enclave.signed.so";
static const size_t kMaxSealed = 8192;
static const char* kPoliciesPath = "/home/ubuntu/project/data/policies.json";

static sgx_enclave_id_t g_eid = 0;

void ocall_print(const char* str) {
    if (str) {
        std::cout << str << std::endl;
    }
}

static bool read_file(const std::string& path, std::string& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return false;
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

static bool write_file(const std::string& path, const std::string& data) {
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        return false;
    }
    out.write(data.data(), static_cast<std::streamsize>(data.size()));
    return true;
}

static std::string hex_encode(const uint8_t* data, size_t len) {
    static const char* kHex = "0123456789abcdef";
    std::string out;
    out.reserve(len * 2);
    for (size_t i = 0; i < len; ++i) {
        uint8_t b = data[i];
        out.push_back(kHex[b >> 4]);
        out.push_back(kHex[b & 0x0f]);
    }
    return out;
}

static std::vector<uint8_t> hex_decode(const std::string& hex) {
    std::string clean;
    clean.reserve(hex.size());
    for (char c : hex) {
        if (!std::isspace(static_cast<unsigned char>(c))) {
            clean.push_back(c);
        }
    }
    if (clean.rfind("0x", 0) == 0 || clean.rfind("0X", 0) == 0) {
        clean = clean.substr(2);
    }
    std::vector<uint8_t> out;
    if (clean.size() % 2 != 0) {
        return out;
    }
    out.reserve(clean.size() / 2);
    for (size_t i = 0; i < clean.size(); i += 2) {
        std::string byte_str = clean.substr(i, 2);
        try {
            uint8_t b = static_cast<uint8_t>(std::stoul(byte_str, nullptr, 16));
            out.push_back(b);
        } catch (...) {
            out.clear();
            return out;
        }
    }
    return out;
}

static std::string trim_hex(const std::string& hex) {
    std::string clean;
    clean.reserve(hex.size());
    for (char c : hex) {
        if (!std::isspace(static_cast<unsigned char>(c))) {
            clean.push_back(c);
        }
    }
    if (clean.rfind("0x", 0) == 0 || clean.rfind("0X", 0) == 0) {
        clean = clean.substr(2);
    }
    return clean;
}

static std::string base64_decode(const std::string& in) {
    std::string out;
    out.resize(in.size());
    size_t out_len = 0;
    if (sodium_base642bin(reinterpret_cast<unsigned char*>(&out[0]), out.size(),
                          in.data(), in.size(),
                          nullptr, &out_len, nullptr, sodium_base64_VARIANT_ORIGINAL) != 0) {
        return "";
    }
    out.resize(out_len);
    return out;
}

static std::string find_json_string(const std::string& json, const std::string& key) {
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

static std::string find_json_object(const std::string& json, const std::string& key) {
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

static bool load_tee_keypair(std::vector<uint8_t>& pub, std::vector<uint8_t>& priv) {
    std::string pub_hex;
    std::string priv_hex;
    if (!read_file("/home/ubuntu/project/aa/tee_pub.key", pub_hex)) {
        return false;
    }
    if (!read_file("/home/ubuntu/project/aa/tee_priv.key", priv_hex)) {
        return false;
    }
    pub = hex_decode(pub_hex);
    priv = hex_decode(priv_hex);
    return pub.size() == crypto_box_PUBLICKEYBYTES && priv.size() == crypto_box_SECRETKEYBYTES;
}

static bool ensure_signing_key() {
    std::string sealed_path = "/home/ubuntu/project/pdp/sealed/tee_sign_key.bin";
    std::string sealed_data;
    std::vector<uint8_t> sealed_in;
    if (read_file(sealed_path, sealed_data)) {
        sealed_in.assign(sealed_data.begin(), sealed_data.end());
    }

    std::vector<uint8_t> sealed_out(kMaxSealed, 0);
    uint32_t sealed_out_size = 0;
    uint8_t pubkey[64] = {0};

    sgx_status_t call_ret = SGX_SUCCESS;
    sgx_status_t ret = ecall_get_or_create_key(
        g_eid,
        &call_ret,
        sealed_in.empty() ? nullptr : sealed_in.data(),
        static_cast<uint32_t>(sealed_in.size()),
        sealed_out.data(),
        static_cast<uint32_t>(sealed_out.size()),
        &sealed_out_size,
        pubkey);
    if (ret != SGX_SUCCESS || call_ret != SGX_SUCCESS) {
        return false;
    }

    if (!sealed_in.empty()) {
        return true;
    }

    sealed_out.resize(sealed_out_size);
    write_file(sealed_path, std::string(reinterpret_cast<char*>(sealed_out.data()), sealed_out.size()));
    write_file("/home/ubuntu/project/pdp/tee_sign_pub.hex", hex_encode(pubkey, sizeof(pubkey)));
    return true;
}

static bool load_policies() {
    std::string policies;
    if (!read_file(kPoliciesPath, policies)) {
        return false;
    }
    sgx_status_t call_ret = SGX_SUCCESS;
    sgx_status_t ret = ecall_load_policies(
        g_eid,
        &call_ret,
        reinterpret_cast<uint8_t*>(&policies[0]),
        static_cast<uint32_t>(policies.size()));
    return ret == SGX_SUCCESS && call_ret == SGX_SUCCESS;
}

int main() {
    if (sodium_init() < 0) {
        std::cerr << "libsodium init failed\n";
        return 1;
    }

    sgx_launch_token_t token = {0};
    int updated = 0;
    sgx_status_t ret = sgx_create_enclave(kEnclavePath, SGX_DEBUG_FLAG, &token, &updated, &g_eid, nullptr);
    if (ret != SGX_SUCCESS) {
        std::cerr << "sgx_create_enclave failed: " << ret << "\n";
        return 1;
    }

    mkdir("/home/ubuntu/project/pdp/sealed", 0777);
    if (!ensure_signing_key()) {
        std::cerr << "failed to init signing key\n";
        return 1;
    }
    if (!load_policies()) {
        std::cerr << "failed to load policies into enclave\n";
        return 1;
    }

    httplib::Server server;

    server.Get("/health", [](const httplib::Request&, httplib::Response& res) {
        res.set_content("{\"status\":\"ok\"}", "application/json");
    });

    server.Get("/pubkey", [](const httplib::Request&, httplib::Response& res) {
        std::string pub;
        if (read_file("/home/ubuntu/project/pdp/tee_sign_pub.hex", pub)) {
            res.set_content("{\"pubkey\":\"" + pub + "\"}", "application/json");
            return;
        }
        res.status = 500;
        res.set_content("{\"error\":\"pubkey missing\"}", "application/json");
    });

    server.Post("/register", [](const httplib::Request& req, httplib::Response& res) {
        std::vector<uint8_t> pub, priv;
        if (!load_tee_keypair(pub, priv)) {
            res.status = 500;
            res.set_content("{\"error\":\"tee keypair missing\"}", "application/json");
            return;
        }

        std::string msg_r3 = find_json_string(req.body, "msg_r3");
        if (msg_r3.empty()) {
            res.status = 400;
            res.set_content("{\"error\":\"msg_r3 missing\"}", "application/json");
            return;
        }
        std::string cipher = base64_decode(msg_r3);
        if (cipher.empty()) {
            res.status = 400;
            res.set_content("{\"error\":\"base64 decode failed\"}", "application/json");
            return;
        }

        std::string plaintext;
        plaintext.resize(cipher.size());
        if (crypto_box_seal_open(reinterpret_cast<unsigned char*>(&plaintext[0]),
                                 reinterpret_cast<const unsigned char*>(cipher.data()),
                                 cipher.size(),
                                 pub.data(),
                                 priv.data()) != 0) {
            res.status = 400;
            res.set_content("{\"error\":\"decrypt failed\"}", "application/json");
            return;
        }
        plaintext.resize(cipher.size() - crypto_box_SEALBYTES);

        std::string regcred_json = find_json_object(plaintext, "regcred");
        std::string sig_hex = find_json_string(plaintext, "sig_aa");
        if (regcred_json.empty() || sig_hex.empty()) {
            res.status = 400;
            res.set_content("{\"error\":\"regcred or sig_aa missing\"}", "application/json");
            return;
        }

        std::string uid = find_json_string(regcred_json, "UID");
        if (uid.empty()) {
            res.status = 400;
            res.set_content("{\"error\":\"UID missing\"}", "application/json");
            return;
        }

        std::vector<uint8_t> sig = hex_decode(sig_hex);
        std::vector<uint8_t> regcred_bytes(regcred_json.begin(), regcred_json.end());

        std::vector<uint8_t> attr_sealed(kMaxSealed, 0);
        std::vector<uint8_t> policy_sealed(kMaxSealed, 0);
        uint32_t attr_sealed_size = 0;
        uint32_t policy_sealed_size = 0;
        uint8_t attr_commit[32] = {0};
        uint8_t policy_commit[32] = {0};
        uint32_t subject_ver = 0;
        uint32_t policy_ver = 0;

        sgx_status_t call_ret = SGX_SUCCESS;
        sgx_status_t ret = ecall_register(
            g_eid,
            &call_ret,
            regcred_bytes.data(),
            static_cast<uint32_t>(regcred_bytes.size()),
            sig.data(),
            static_cast<uint32_t>(sig.size()),
            attr_sealed.data(),
            static_cast<uint32_t>(attr_sealed.size()),
            policy_sealed.data(),
            static_cast<uint32_t>(policy_sealed.size()),
            &attr_sealed_size,
            &policy_sealed_size,
            attr_commit,
            policy_commit,
            &subject_ver,
            &policy_ver);
        if (ret != SGX_SUCCESS || call_ret != SGX_SUCCESS) {
            res.status = 500;
            res.set_content("{\"error\":\"ecall_register failed\"}", "application/json");
            return;
        }

        attr_sealed.resize(attr_sealed_size);
        policy_sealed.resize(policy_sealed_size);
        write_file("/home/ubuntu/project/pdp/sealed/attr_" + uid + ".bin",
                   std::string(reinterpret_cast<char*>(attr_sealed.data()), attr_sealed.size()));
        write_file("/home/ubuntu/project/pdp/sealed/policy_" + uid + ".bin",
                   std::string(reinterpret_cast<char*>(policy_sealed.data()), policy_sealed.size()));

        std::string resp = "{\"attrCommit\":\"0x" + hex_encode(attr_commit, 32) +
                           "\",\"policyCommit\":\"0x" + hex_encode(policy_commit, 32) +
                           "\",\"subjectVer\":" + std::to_string(subject_ver) +
                           ",\"policyVer\":" + std::to_string(policy_ver) + "}";
        res.set_content(resp, "application/json");
    });

    server.Post("/evaluate", [](const httplib::Request& req, httplib::Response& res) {
        std::string req_id_hex = find_json_string(req.body, "reqId");
        std::string subject_uid_hex = find_json_string(req.body, "subjectUid");
        std::string object_uid_hex = find_json_string(req.body, "objectUid");
        std::string action_hex = find_json_string(req.body, "action");
        std::string action_name = find_json_string(req.body, "actionName");
        std::string env_json = find_json_object(req.body, "env");
        if (env_json.empty()) {
            env_json = "{}";
        }

        std::vector<uint8_t> req_id = hex_decode(req_id_hex);
        std::vector<uint8_t> subject_uid = hex_decode(subject_uid_hex);
        std::vector<uint8_t> object_uid = hex_decode(object_uid_hex);
        std::vector<uint8_t> action = hex_decode(action_hex);
        std::vector<uint8_t> env(env_json.begin(), env_json.end());

        if (req_id.empty() || subject_uid.empty() || object_uid.empty() || action.empty()) {
            res.status = 400;
            res.set_content("{\"error\":\"missing fields\"}", "application/json");
            return;
        }

        std::string subject_uid_clean = trim_hex(subject_uid_hex);
        std::string object_uid_clean = trim_hex(object_uid_hex);
        std::string subject_sealed;
        std::string object_sealed;
        if (!read_file("/home/ubuntu/project/pdp/sealed/attr_" + subject_uid_clean + ".bin", subject_sealed) ||
            !read_file("/home/ubuntu/project/pdp/sealed/attr_" + object_uid_clean + ".bin", object_sealed)) {
            res.status = 404;
            res.set_content("{\"error\":\"sealed regcred missing\"}", "application/json");
            return;
        }

        uint8_t decision = 0;
        uint32_t reason_code = 0;
        uint32_t subject_ver = 0;
        uint32_t policy_ver = 0;
        uint8_t decision_hash[32] = {0};
        uint8_t sig_tee[64] = {0};

        auto start = std::chrono::steady_clock::now();
        sgx_status_t call_ret = SGX_SUCCESS;
        sgx_status_t ret = ecall_evaluate(
            g_eid,
            &call_ret,
            req_id.data(), static_cast<uint32_t>(req_id.size()),
            subject_uid.data(), static_cast<uint32_t>(subject_uid.size()),
            object_uid.data(), static_cast<uint32_t>(object_uid.size()),
            action.data(), static_cast<uint32_t>(action.size()),
            action_name.empty() ? nullptr : reinterpret_cast<uint8_t*>(&action_name[0]),
            static_cast<uint32_t>(action_name.size()),
            env.data(), static_cast<uint32_t>(env.size()),
            reinterpret_cast<uint8_t*>(&subject_sealed[0]), static_cast<uint32_t>(subject_sealed.size()),
            reinterpret_cast<uint8_t*>(&object_sealed[0]), static_cast<uint32_t>(object_sealed.size()),
            &decision, &reason_code, &subject_ver, &policy_ver,
            decision_hash, sig_tee);
        auto end = std::chrono::steady_clock::now();
        if (ret != SGX_SUCCESS || call_ret != SGX_SUCCESS) {
            res.status = 500;
            res.set_content("{\"error\":\"ecall_evaluate failed\"}", "application/json");
            return;
        }
        auto pdp_us = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

        std::string resp = std::string("{\"decision\":") + (decision ? "true" : "false") +
                           ",\"reasonCode\":" + std::to_string(reason_code) +
                           ",\"subjectVer\":" + std::to_string(subject_ver) +
                           ",\"policyVer\":" + std::to_string(policy_ver) +
                           ",\"decisionHash\":\"0x" + hex_encode(decision_hash, 32) +
                           "\",\"sigTEE\":\"0x" + hex_encode(sig_tee, 64) +
                           "\",\"pdpProcessUs\":" + std::to_string(pdp_us) + "}";
        res.set_content(resp, "application/json");
    });

    std::cout << "PDP host listening on 0.0.0.0:9000\n";
    server.listen("0.0.0.0", 9000);

    sgx_destroy_enclave(g_eid);
    return 0;
}
