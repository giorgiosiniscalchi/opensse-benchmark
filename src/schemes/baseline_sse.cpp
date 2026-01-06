/**
 * Baseline SSE Scheme Implementation
 * 
 * Simple encrypted inverted index for comparison purposes.
 * Uses HMAC-SHA256 for PRF and AES-256-GCM for encryption.
 */

#include "schemes.hpp"
#include "crypto_utils.hpp"

#include <unordered_map>
#include <unordered_set>
#include <algorithm>
#include <cstring>
#include <stdexcept>

namespace opensse_bench {

// ============================================================================
// BaselineSSE Implementation
// ============================================================================

struct BaselineSSE::Impl {
    crypto::Key master_key;
    crypto::Key index_key;
    crypto::Key enc_key;
    
    // Plaintext index (temporary, during build)
    std::unordered_map<std::string, std::unordered_set<uint32_t>> plaintext_index;
    
    // Encrypted index: PRF(key, keyword) -> encrypted posting list
    std::unordered_map<std::string, std::vector<uint8_t>> encrypted_index;
    
    bool index_built = false;
    size_t total_entries = 0;
};

BaselineSSE::BaselineSSE() : impl_(std::make_unique<Impl>()) {}

BaselineSSE::~BaselineSSE() = default;

void BaselineSSE::setup(const std::vector<uint8_t>& key) {
    if (key.size() < crypto::KEY_SIZE) {
        throw std::runtime_error("Key too short, need at least 32 bytes");
    }
    
    std::copy_n(key.begin(), crypto::KEY_SIZE, impl_->master_key.begin());
    
    // Derive subkeys
    auto index_key_bytes = crypto::derive_key(impl_->master_key, "index_key");
    auto enc_key_bytes = crypto::derive_key(impl_->master_key, "encryption_key");
    
    std::copy_n(index_key_bytes.begin(), crypto::KEY_SIZE, impl_->index_key.begin());
    std::copy_n(enc_key_bytes.begin(), crypto::KEY_SIZE, impl_->enc_key.begin());
    
    // Clear any existing data
    impl_->plaintext_index.clear();
    impl_->encrypted_index.clear();
    impl_->index_built = false;
    impl_->total_entries = 0;
}

void BaselineSSE::add_document(uint32_t doc_id, const std::vector<std::string>& keywords) {
    if (impl_->index_built) {
        throw std::runtime_error("Cannot add documents after index is built");
    }
    
    for (const auto& keyword : keywords) {
        // Normalize keyword to lowercase
        std::string kw = keyword;
        std::transform(kw.begin(), kw.end(), kw.begin(), ::tolower);
        
        impl_->plaintext_index[kw].insert(doc_id);
        impl_->total_entries++;
    }
}

void BaselineSSE::build_index() {
    for (const auto& [keyword, doc_ids] : impl_->plaintext_index) {
        // Generate label: PRF(index_key, keyword)
        std::string label = crypto::prf(impl_->index_key, keyword);
        
        // Serialize document IDs
        std::vector<uint8_t> posting_list;
        posting_list.reserve(doc_ids.size() * 4);
        
        for (uint32_t doc_id : doc_ids) {
            auto bytes = crypto::uint32_to_bytes(doc_id);
            posting_list.insert(posting_list.end(), bytes.begin(), bytes.end());
        }
        
        // Encrypt posting list
        std::vector<uint8_t> encrypted = crypto::aes_gcm_encrypt(
            impl_->enc_key, posting_list
        );
        
        impl_->encrypted_index[label] = std::move(encrypted);
    }
    
    // Clear plaintext index
    impl_->plaintext_index.clear();
    impl_->index_built = true;
}

std::vector<uint8_t> BaselineSSE::gen_trapdoor(const std::string& keyword) {
    std::string kw = keyword;
    std::transform(kw.begin(), kw.end(), kw.begin(), ::tolower);
    
    std::string label = crypto::prf(impl_->index_key, kw);
    return std::vector<uint8_t>(label.begin(), label.end());
}

std::vector<uint32_t> BaselineSSE::search(const std::vector<uint8_t>& trapdoor) {
    std::string label(trapdoor.begin(), trapdoor.end());
    
    auto it = impl_->encrypted_index.find(label);
    if (it == impl_->encrypted_index.end()) {
        return {};
    }
    
    // Decrypt posting list
    std::vector<uint8_t> decrypted = crypto::aes_gcm_decrypt(
        impl_->enc_key, it->second
    );
    
    // Deserialize document IDs
    std::vector<uint32_t> results;
    results.reserve(decrypted.size() / 4);
    
    for (size_t i = 0; i + 4 <= decrypted.size(); i += 4) {
        uint32_t doc_id = crypto::bytes_to_uint32(decrypted, i);
        results.push_back(doc_id);
    }
    
    return results;
}

size_t BaselineSSE::index_size() const {
    size_t size = 0;
    for (const auto& [label, data] : impl_->encrypted_index) {
        size += label.size() + data.size();
    }
    return size;
}

size_t BaselineSSE::num_entries() const {
    return impl_->total_entries;
}

// ============================================================================
// DianaSSE Implementation (Forward-Private)
// ============================================================================

struct DianaSSE::Impl {
    crypto::Key master_key;
    crypto::Key kw_key;   // For keyword tokens
    crypto::Key enc_key;  // For encryption
    
    // Counters for each keyword (for forward privacy)
    std::unordered_map<std::string, uint32_t> keyword_counters;
    
    // Plaintext index (temporary)
    std::unordered_map<std::string, std::vector<uint32_t>> plaintext_index;
    
    // Encrypted index: token -> encrypted_doc_id
    std::unordered_map<std::string, std::vector<uint8_t>> encrypted_index;
    
    bool index_built = false;
    size_t total_entries = 0;
    
    // Generate token for (keyword, counter)
    std::string derive_token(const std::string& keyword, uint32_t counter) {
        std::string input = keyword + "||" + std::to_string(counter);
        return crypto::prf(kw_key, input);
    }
};

DianaSSE::DianaSSE() : impl_(std::make_unique<Impl>()) {}

DianaSSE::~DianaSSE() = default;

void DianaSSE::setup(const std::vector<uint8_t>& key) {
    if (key.size() < crypto::KEY_SIZE) {
        throw std::runtime_error("Key too short");
    }
    
    std::copy_n(key.begin(), crypto::KEY_SIZE, impl_->master_key.begin());
    
    auto kw_key_bytes = crypto::derive_key(impl_->master_key, "keyword_key");
    auto enc_key_bytes = crypto::derive_key(impl_->master_key, "encryption_key");
    
    std::copy_n(kw_key_bytes.begin(), crypto::KEY_SIZE, impl_->kw_key.begin());
    std::copy_n(enc_key_bytes.begin(), crypto::KEY_SIZE, impl_->enc_key.begin());
    
    impl_->keyword_counters.clear();
    impl_->plaintext_index.clear();
    impl_->encrypted_index.clear();
    impl_->index_built = false;
    impl_->total_entries = 0;
}

void DianaSSE::add_document(uint32_t doc_id, const std::vector<std::string>& keywords) {
    if (impl_->index_built) {
        throw std::runtime_error("Cannot add documents after index is built");
    }
    
    for (const auto& keyword : keywords) {
        std::string kw = keyword;
        std::transform(kw.begin(), kw.end(), kw.begin(), ::tolower);
        
        impl_->plaintext_index[kw].push_back(doc_id);
        impl_->total_entries++;
    }
}

void DianaSSE::build_index() {
    // For each keyword, create entries with counters
    for (const auto& [keyword, doc_ids] : impl_->plaintext_index) {
        uint32_t counter = 0;
        
        for (uint32_t doc_id : doc_ids) {
            // Generate token for (keyword, counter)
            std::string token = impl_->derive_token(keyword, counter);
            
            // Encrypt document ID
            auto doc_id_bytes = crypto::uint32_to_bytes(doc_id);
            auto encrypted = crypto::aes_gcm_encrypt(impl_->enc_key, doc_id_bytes);
            
            impl_->encrypted_index[token] = encrypted;
            counter++;
        }
        
        // Store final counter
        impl_->keyword_counters[keyword] = counter;
    }
    
    impl_->plaintext_index.clear();
    impl_->index_built = true;
}

std::vector<uint8_t> DianaSSE::gen_trapdoor(const std::string& keyword) {
    std::string kw = keyword;
    std::transform(kw.begin(), kw.end(), kw.begin(), ::tolower);
    
    // Get counter for keyword
    uint32_t count = 0;
    auto it = impl_->keyword_counters.find(kw);
    if (it != impl_->keyword_counters.end()) {
        count = it->second;
    }
    
    // Serialize: keyword_hash || count
    auto kw_hash = crypto::prf_bytes(impl_->kw_key, kw);
    kw_hash.resize(16);  // Truncate to 16 bytes
    
    auto count_bytes = crypto::uint32_to_bytes(count);
    
    std::vector<uint8_t> trapdoor;
    trapdoor.reserve(20);
    trapdoor.insert(trapdoor.end(), kw_hash.begin(), kw_hash.end());
    trapdoor.insert(trapdoor.end(), count_bytes.begin(), count_bytes.end());
    
    return trapdoor;
}

std::vector<uint32_t> DianaSSE::search(const std::vector<uint8_t>& trapdoor) {
    if (trapdoor.size() < 20) {
        return {};
    }
    
    // Parse trapdoor
    std::vector<uint8_t> kw_hash(trapdoor.begin(), trapdoor.begin() + 16);
    uint32_t count = crypto::bytes_to_uint32(trapdoor, 16);
    
    // Reconstruct keyword hash for token generation
    // In real Diana, we'd use the actual keyword; here we search all counters
    
    std::vector<uint32_t> results;
    results.reserve(count);
    
    // Search through all counters [0, count)
    // We need to reconstruct the tokens - this is a simplified version
    // In the real implementation, we'd derive tokens from the trapdoor
    
    for (const auto& [keyword, kw_count] : impl_->keyword_counters) {
        auto test_hash = crypto::prf_bytes(impl_->kw_key, keyword);
        test_hash.resize(16);
        
        if (test_hash == kw_hash) {
            // Found the keyword, now retrieve all entries
            for (uint32_t c = 0; c < kw_count; c++) {
                std::string token = impl_->derive_token(keyword, c);
                
                auto it = impl_->encrypted_index.find(token);
                if (it != impl_->encrypted_index.end()) {
                    auto decrypted = crypto::aes_gcm_decrypt(impl_->enc_key, it->second);
                    if (decrypted.size() >= 4) {
                        uint32_t doc_id = crypto::bytes_to_uint32(decrypted, 0);
                        results.push_back(doc_id);
                    }
                }
            }
            break;
        }
    }
    
    return results;
}

size_t DianaSSE::index_size() const {
    size_t size = 0;
    for (const auto& [token, data] : impl_->encrypted_index) {
        size += token.size() + data.size();
    }
    return size;
}

size_t DianaSSE::num_entries() const {
    return impl_->total_entries;
}

// ============================================================================
// SophosSSE Implementation (Placeholder)
// ============================================================================

struct SophosSSE::Impl {
    // Sophos uses RSA trapdoor permutations
    // This is a simplified placeholder that behaves like Diana
    crypto::Key master_key;
    crypto::Key kw_key;
    crypto::Key enc_key;
    
    std::unordered_map<std::string, uint32_t> keyword_counters;
    std::unordered_map<std::string, std::vector<uint32_t>> plaintext_index;
    std::unordered_map<std::string, std::vector<uint8_t>> encrypted_index;
    
    bool index_built = false;
    size_t total_entries = 0;
    
    std::string derive_token(const std::string& keyword, uint32_t counter) {
        // In real Sophos, this would use RSA
        std::string input = "sophos||" + keyword + "||" + std::to_string(counter);
        return crypto::prf(kw_key, input);
    }
};

SophosSSE::SophosSSE() : impl_(std::make_unique<Impl>()) {}

SophosSSE::~SophosSSE() = default;

void SophosSSE::setup(const std::vector<uint8_t>& key) {
    if (key.size() < crypto::KEY_SIZE) {
        throw std::runtime_error("Key too short");
    }
    
    std::copy_n(key.begin(), crypto::KEY_SIZE, impl_->master_key.begin());
    
    auto kw_key_bytes = crypto::derive_key(impl_->master_key, "sophos_kw_key");
    auto enc_key_bytes = crypto::derive_key(impl_->master_key, "sophos_enc_key");
    
    std::copy_n(kw_key_bytes.begin(), crypto::KEY_SIZE, impl_->kw_key.begin());
    std::copy_n(enc_key_bytes.begin(), crypto::KEY_SIZE, impl_->enc_key.begin());
    
    impl_->keyword_counters.clear();
    impl_->plaintext_index.clear();
    impl_->encrypted_index.clear();
    impl_->index_built = false;
    impl_->total_entries = 0;
}

void SophosSSE::add_document(uint32_t doc_id, const std::vector<std::string>& keywords) {
    if (impl_->index_built) {
        throw std::runtime_error("Cannot add documents after index is built");
    }
    
    for (const auto& keyword : keywords) {
        std::string kw = keyword;
        std::transform(kw.begin(), kw.end(), kw.begin(), ::tolower);
        impl_->plaintext_index[kw].push_back(doc_id);
        impl_->total_entries++;
    }
}

void SophosSSE::build_index() {
    for (const auto& [keyword, doc_ids] : impl_->plaintext_index) {
        uint32_t counter = 0;
        
        for (uint32_t doc_id : doc_ids) {
            std::string token = impl_->derive_token(keyword, counter);
            auto doc_id_bytes = crypto::uint32_to_bytes(doc_id);
            auto encrypted = crypto::aes_gcm_encrypt(impl_->enc_key, doc_id_bytes);
            impl_->encrypted_index[token] = encrypted;
            counter++;
        }
        
        impl_->keyword_counters[keyword] = counter;
    }
    
    impl_->plaintext_index.clear();
    impl_->index_built = true;
}

std::vector<uint8_t> SophosSSE::gen_trapdoor(const std::string& keyword) {
    std::string kw = keyword;
    std::transform(kw.begin(), kw.end(), kw.begin(), ::tolower);
    
    uint32_t count = 0;
    auto it = impl_->keyword_counters.find(kw);
    if (it != impl_->keyword_counters.end()) {
        count = it->second;
    }
    
    auto kw_hash = crypto::prf_bytes(impl_->kw_key, "sophos||" + kw);
    kw_hash.resize(16);
    
    auto count_bytes = crypto::uint32_to_bytes(count);
    
    std::vector<uint8_t> trapdoor;
    trapdoor.reserve(20);
    trapdoor.insert(trapdoor.end(), kw_hash.begin(), kw_hash.end());
    trapdoor.insert(trapdoor.end(), count_bytes.begin(), count_bytes.end());
    
    return trapdoor;
}

std::vector<uint32_t> SophosSSE::search(const std::vector<uint8_t>& trapdoor) {
    if (trapdoor.size() < 20) {
        return {};
    }
    
    std::vector<uint8_t> kw_hash(trapdoor.begin(), trapdoor.begin() + 16);
    uint32_t count = crypto::bytes_to_uint32(trapdoor, 16);
    
    std::vector<uint32_t> results;
    results.reserve(count);
    
    for (const auto& [keyword, kw_count] : impl_->keyword_counters) {
        auto test_hash = crypto::prf_bytes(impl_->kw_key, "sophos||" + keyword);
        test_hash.resize(16);
        
        if (test_hash == kw_hash) {
            for (uint32_t c = 0; c < kw_count; c++) {
                std::string token = impl_->derive_token(keyword, c);
                
                auto it = impl_->encrypted_index.find(token);
                if (it != impl_->encrypted_index.end()) {
                    auto decrypted = crypto::aes_gcm_decrypt(impl_->enc_key, it->second);
                    if (decrypted.size() >= 4) {
                        uint32_t doc_id = crypto::bytes_to_uint32(decrypted, 0);
                        results.push_back(doc_id);
                    }
                }
            }
            break;
        }
    }
    
    return results;
}

size_t SophosSSE::index_size() const {
    size_t size = 0;
    for (const auto& [token, data] : impl_->encrypted_index) {
        size += token.size() + data.size();
    }
    return size;
}

size_t SophosSSE::num_entries() const {
    return impl_->total_entries;
}

// ============================================================================
// Factory Functions
// ============================================================================

std::unique_ptr<SSEScheme> create_scheme(const std::string& name) {
    std::string lower_name = name;
    std::transform(lower_name.begin(), lower_name.end(), lower_name.begin(), ::tolower);
    
    if (lower_name == "baseline" || lower_name == "basic") {
        return std::make_unique<BaselineSSE>();
    }
    else if (lower_name == "diana") {
        return std::make_unique<DianaSSE>();
    }
    else if (lower_name == "sophos") {
        return std::make_unique<SophosSSE>();
    }
    
    return nullptr;
}

std::vector<std::string> available_schemes() {
    return {"baseline", "diana", "sophos"};
}

} // namespace opensse_bench
