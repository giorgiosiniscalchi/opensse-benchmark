#ifndef OPENSSE_SCHEMES_HPP
#define OPENSSE_SCHEMES_HPP

#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <memory>
#include <cstdint>

namespace opensse_bench {

/**
 * Security properties of an SSE scheme
 */
struct SecurityProperties {
    bool forward_privacy = false;
    bool backward_privacy = false;
    bool search_pattern_leakage = true;
    bool access_pattern_leakage = true;
    bool volume_hiding = false;
    std::string backward_privacy_type = "none";  // "none", "Type-I", "Type-II", "Type-III"
};

/**
 * Abstract base class for SSE schemes
 */
class SSEScheme {
public:
    virtual ~SSEScheme() = default;
    
    /**
     * Get scheme name
     */
    virtual std::string name() const = 0;
    
    /**
     * Get scheme type description
     */
    virtual std::string type() const = 0;
    
    /**
     * Get security properties
     */
    virtual SecurityProperties security_properties() const = 0;
    
    /**
     * Initialize the scheme with a master key
     * @param key Master key bytes (typically 32 bytes)
     */
    virtual void setup(const std::vector<uint8_t>& key) = 0;
    
    /**
     * Add a document to the index
     * @param doc_id Document identifier
     * @param keywords Keywords associated with document
     */
    virtual void add_document(uint32_t doc_id, const std::vector<std::string>& keywords) = 0;
    
    /**
     * Build the encrypted index (call after adding all documents)
     */
    virtual void build_index() = 0;
    
    /**
     * Generate search trapdoor for a keyword
     * @param keyword Keyword to search
     * @return Serialized trapdoor
     */
    virtual std::vector<uint8_t> gen_trapdoor(const std::string& keyword) = 0;
    
    /**
     * Execute search with trapdoor
     * @param trapdoor Serialized trapdoor
     * @return List of matching document IDs
     */
    virtual std::vector<uint32_t> search(const std::vector<uint8_t>& trapdoor) = 0;
    
    /**
     * Convenience method: search by keyword
     * @param keyword Keyword to search
     * @return List of matching document IDs
     */
    std::vector<uint32_t> search_keyword(const std::string& keyword) {
        auto trapdoor = gen_trapdoor(keyword);
        return search(trapdoor);
    }
    
    /**
     * Get index size in bytes
     */
    virtual size_t index_size() const = 0;
    
    /**
     * Get number of indexed entries (keyword-document pairs)
     */
    virtual size_t num_entries() const = 0;
    
    /**
     * Check if scheme supports updates
     */
    virtual bool supports_updates() const { return false; }
    
    /**
     * Check if scheme supports deletions
     */
    virtual bool supports_deletions() const { return false; }
};

// ============================================================================
// Baseline Implementation (Simple Encrypted Inverted Index)
// ============================================================================

/**
 * Baseline SSE - Simple encrypted inverted index
 * 
 * This is a basic implementation for comparison purposes.
 * - Search: O(1) lookup + O(k) result decryption
 * - No forward/backward privacy
 * - Standard search/access pattern leakage
 */
class BaselineSSE : public SSEScheme {
public:
    BaselineSSE();
    ~BaselineSSE() override;
    
    std::string name() const override { return "Baseline"; }
    std::string type() const override { return "encrypted_inverted_index"; }
    
    SecurityProperties security_properties() const override {
        return SecurityProperties{
            .forward_privacy = false,
            .backward_privacy = false,
            .search_pattern_leakage = true,
            .access_pattern_leakage = true,
            .volume_hiding = false,
            .backward_privacy_type = "none"
        };
    }
    
    void setup(const std::vector<uint8_t>& key) override;
    void add_document(uint32_t doc_id, const std::vector<std::string>& keywords) override;
    void build_index() override;
    std::vector<uint8_t> gen_trapdoor(const std::string& keyword) override;
    std::vector<uint32_t> search(const std::vector<uint8_t>& trapdoor) override;
    size_t index_size() const override;
    size_t num_entries() const override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// ============================================================================
// Diana Implementation (Forward-Private)
// ============================================================================

/**
 * Diana - Forward-private SSE using constrained PRFs
 * 
 * Based on: Bost et al., "Forward Secure Searchable Encryption" (USENIX 2017)
 * 
 * - Search: O(n_w) where n_w = results for keyword w
 * - Update: O(1) 
 * - Forward privacy: Yes
 * - Backward privacy: No
 */
class DianaSSE : public SSEScheme {
public:
    DianaSSE();
    ~DianaSSE() override;
    
    std::string name() const override { return "Diana"; }
    std::string type() const override { return "forward_private"; }
    
    SecurityProperties security_properties() const override {
        return SecurityProperties{
            .forward_privacy = true,
            .backward_privacy = false,
            .search_pattern_leakage = true,
            .access_pattern_leakage = true,
            .volume_hiding = false,
            .backward_privacy_type = "none"
        };
    }
    
    void setup(const std::vector<uint8_t>& key) override;
    void add_document(uint32_t doc_id, const std::vector<std::string>& keywords) override;
    void build_index() override;
    std::vector<uint8_t> gen_trapdoor(const std::string& keyword) override;
    std::vector<uint32_t> search(const std::vector<uint8_t>& trapdoor) override;
    size_t index_size() const override;
    size_t num_entries() const override;
    
    bool supports_updates() const override { return true; }

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// ============================================================================
// Sophos Implementation (Forward-Private with RSA)
// ============================================================================

/**
 * Sophos (Σoφoς) - Forward-private SSE using trapdoor permutations
 * 
 * Based on: Bost, "Σoφoς: Forward Secure Searchable Encryption" (CCS 2016)
 * 
 * - Search: O(n_w) 
 * - Update: O(1)
 * - Forward privacy: Yes (via RSA trapdoor permutation)
 * - Note: Slower than Diana due to RSA operations
 */
class SophosSSE : public SSEScheme {
public:
    SophosSSE();
    ~SophosSSE() override;
    
    std::string name() const override { return "Sophos"; }
    std::string type() const override { return "forward_private_rsa"; }
    
    SecurityProperties security_properties() const override {
        return SecurityProperties{
            .forward_privacy = true,
            .backward_privacy = false,
            .search_pattern_leakage = true,
            .access_pattern_leakage = true,
            .volume_hiding = false,
            .backward_privacy_type = "none"
        };
    }
    
    void setup(const std::vector<uint8_t>& key) override;
    void add_document(uint32_t doc_id, const std::vector<std::string>& keywords) override;
    void build_index() override;
    std::vector<uint8_t> gen_trapdoor(const std::string& keyword) override;
    std::vector<uint32_t> search(const std::vector<uint8_t>& trapdoor) override;
    size_t index_size() const override;
    size_t num_entries() const override;
    
    bool supports_updates() const override { return true; }

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// ============================================================================
// Factory Function
// ============================================================================

/**
 * Create an SSE scheme by name
 * @param name Scheme name ("baseline", "diana", "sophos")
 * @return Unique pointer to scheme, or nullptr if unknown
 */
std::unique_ptr<SSEScheme> create_scheme(const std::string& name);

/**
 * Get list of available schemes
 */
std::vector<std::string> available_schemes();

} // namespace opensse_bench

#endif // OPENSSE_SCHEMES_HPP
