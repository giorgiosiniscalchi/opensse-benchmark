/**
 * Cryptographic Utilities Implementation
 * 
 * Uses OpenSSL for all cryptographic operations.
 */

#include "crypto_utils.hpp"

#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <openssl/rand.h>
#include <openssl/err.h>
#include <openssl/kdf.h>

#include <stdexcept>
#include <sstream>
#include <iomanip>
#include <cstring>

namespace opensse_bench {
namespace crypto {

// ============================================================================
// Random Generation
// ============================================================================

std::vector<uint8_t> random_bytes(size_t length) {
    std::vector<uint8_t> buffer(length);
    if (RAND_bytes(buffer.data(), static_cast<int>(length)) != 1) {
        throw std::runtime_error("Failed to generate random bytes");
    }
    return buffer;
}

Key random_key() {
    Key key;
    if (RAND_bytes(key.data(), KEY_SIZE) != 1) {
        throw std::runtime_error("Failed to generate random key");
    }
    return key;
}

// ============================================================================
// HMAC-SHA256
// ============================================================================

Hash hmac_sha256(const std::vector<uint8_t>& key, const std::string& message) {
    Hash result;
    unsigned int result_len = 0;
    
    HMAC(EVP_sha256(),
         key.data(), static_cast<int>(key.size()),
         reinterpret_cast<const unsigned char*>(message.data()),
         message.size(),
         result.data(), &result_len);
    
    return result;
}

Hash hmac_sha256(const Key& key, const std::string& message) {
    Hash result;
    unsigned int result_len = 0;
    
    HMAC(EVP_sha256(),
         key.data(), KEY_SIZE,
         reinterpret_cast<const unsigned char*>(message.data()),
         message.size(),
         result.data(), &result_len);
    
    return result;
}

// ============================================================================
// SHA-256
// ============================================================================

Hash sha256(const std::vector<uint8_t>& data) {
    Hash result;
    
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (!ctx) {
        throw std::runtime_error("Failed to create hash context");
    }
    
    if (EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) != 1 ||
        EVP_DigestUpdate(ctx, data.data(), data.size()) != 1 ||
        EVP_DigestFinal_ex(ctx, result.data(), nullptr) != 1) {
        EVP_MD_CTX_free(ctx);
        throw std::runtime_error("Hash computation failed");
    }
    
    EVP_MD_CTX_free(ctx);
    return result;
}

Hash sha256(const std::string& data) {
    return sha256(std::vector<uint8_t>(data.begin(), data.end()));
}

// ============================================================================
// PRF
// ============================================================================

std::string prf(const Key& key, const std::string& input) {
    Hash result = hmac_sha256(key, input);
    return to_hex(result);
}

std::vector<uint8_t> prf_bytes(const Key& key, const std::string& input) {
    Hash result = hmac_sha256(key, input);
    return std::vector<uint8_t>(result.begin(), result.end());
}

// ============================================================================
// AES-256-GCM Encryption
// ============================================================================

std::vector<uint8_t> aes_gcm_encrypt(
    const Key& key,
    const std::vector<uint8_t>& plaintext,
    const std::vector<uint8_t>& aad
) {
    // Generate random IV
    std::vector<uint8_t> iv = random_bytes(IV_SIZE);
    
    // Output: IV (12) + ciphertext + tag (16)
    std::vector<uint8_t> output(IV_SIZE + plaintext.size() + TAG_SIZE);
    std::memcpy(output.data(), iv.data(), IV_SIZE);
    
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        throw std::runtime_error("Failed to create cipher context");
    }
    
    int len = 0;
    int ciphertext_len = 0;
    
    // Initialize encryption
    if (EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, nullptr, nullptr) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        throw std::runtime_error("Failed to initialize AES-GCM");
    }
    
    // Set IV
    if (EVP_EncryptInit_ex(ctx, nullptr, nullptr, key.data(), iv.data()) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        throw std::runtime_error("Failed to set key/IV");
    }
    
    // Add AAD if provided
    if (!aad.empty()) {
        if (EVP_EncryptUpdate(ctx, nullptr, &len, aad.data(), 
                              static_cast<int>(aad.size())) != 1) {
            EVP_CIPHER_CTX_free(ctx);
            throw std::runtime_error("Failed to add AAD");
        }
    }
    
    // Encrypt
    if (!plaintext.empty()) {
        if (EVP_EncryptUpdate(ctx, output.data() + IV_SIZE, &len, 
                              plaintext.data(), static_cast<int>(plaintext.size())) != 1) {
            EVP_CIPHER_CTX_free(ctx);
            throw std::runtime_error("Encryption failed");
        }
        ciphertext_len = len;
    }
    
    // Finalize
    if (EVP_EncryptFinal_ex(ctx, output.data() + IV_SIZE + ciphertext_len, &len) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        throw std::runtime_error("Encryption finalization failed");
    }
    ciphertext_len += len;
    
    // Get tag
    if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, TAG_SIZE, 
                            output.data() + IV_SIZE + ciphertext_len) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        throw std::runtime_error("Failed to get GCM tag");
    }
    
    EVP_CIPHER_CTX_free(ctx);
    
    output.resize(IV_SIZE + ciphertext_len + TAG_SIZE);
    return output;
}

// ============================================================================
// AES-256-GCM Decryption
// ============================================================================

std::vector<uint8_t> aes_gcm_decrypt(
    const Key& key,
    const std::vector<uint8_t>& ciphertext,
    const std::vector<uint8_t>& aad
) {
    if (ciphertext.size() < IV_SIZE + TAG_SIZE) {
        throw std::runtime_error("Ciphertext too short");
    }
    
    // Extract IV
    std::vector<uint8_t> iv(ciphertext.begin(), ciphertext.begin() + IV_SIZE);
    
    // Ciphertext without IV and tag
    size_t ct_len = ciphertext.size() - IV_SIZE - TAG_SIZE;
    const uint8_t* ct_data = ciphertext.data() + IV_SIZE;
    
    // Tag at the end
    std::vector<uint8_t> tag(ciphertext.end() - TAG_SIZE, ciphertext.end());
    
    std::vector<uint8_t> plaintext(ct_len);
    
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        throw std::runtime_error("Failed to create cipher context");
    }
    
    int len = 0;
    int plaintext_len = 0;
    
    // Initialize decryption
    if (EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, nullptr, nullptr) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        throw std::runtime_error("Failed to initialize AES-GCM decryption");
    }
    
    // Set IV
    if (EVP_DecryptInit_ex(ctx, nullptr, nullptr, key.data(), iv.data()) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        throw std::runtime_error("Failed to set key/IV for decryption");
    }
    
    // Add AAD if provided
    if (!aad.empty()) {
        if (EVP_DecryptUpdate(ctx, nullptr, &len, aad.data(), 
                              static_cast<int>(aad.size())) != 1) {
            EVP_CIPHER_CTX_free(ctx);
            throw std::runtime_error("Failed to add AAD for decryption");
        }
    }
    
    // Decrypt
    if (ct_len > 0) {
        if (EVP_DecryptUpdate(ctx, plaintext.data(), &len, ct_data, 
                              static_cast<int>(ct_len)) != 1) {
            EVP_CIPHER_CTX_free(ctx);
            throw std::runtime_error("Decryption failed");
        }
        plaintext_len = len;
    }
    
    // Set tag
    if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, TAG_SIZE, 
                            const_cast<uint8_t*>(tag.data())) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        throw std::runtime_error("Failed to set GCM tag");
    }
    
    // Finalize and verify tag
    int ret = EVP_DecryptFinal_ex(ctx, plaintext.data() + plaintext_len, &len);
    EVP_CIPHER_CTX_free(ctx);
    
    if (ret <= 0) {
        throw std::runtime_error("GCM tag verification failed");
    }
    
    plaintext_len += len;
    plaintext.resize(plaintext_len);
    return plaintext;
}

// ============================================================================
// Key Derivation (HKDF)
// ============================================================================

std::vector<uint8_t> derive_key(
    const Key& master_key,
    const std::string& info,
    size_t length
) {
    std::vector<uint8_t> output(length);
    
    EVP_PKEY_CTX* ctx = EVP_PKEY_CTX_new_id(EVP_PKEY_HKDF, nullptr);
    if (!ctx) {
        // Fallback to HMAC-based derivation if HKDF not available
        Hash derived = hmac_sha256(master_key, info);
        output.assign(derived.begin(), derived.begin() + std::min(length, HASH_SIZE));
        return output;
    }
    
    if (EVP_PKEY_derive_init(ctx) <= 0 ||
        EVP_PKEY_CTX_set_hkdf_md(ctx, EVP_sha256()) <= 0 ||
        EVP_PKEY_CTX_set1_hkdf_key(ctx, master_key.data(), KEY_SIZE) <= 0 ||
        EVP_PKEY_CTX_set1_hkdf_salt(ctx, nullptr, 0) <= 0 ||
        EVP_PKEY_CTX_add1_hkdf_info(ctx, 
            reinterpret_cast<const unsigned char*>(info.data()), info.size()) <= 0) {
        EVP_PKEY_CTX_free(ctx);
        // Fallback
        Hash derived = hmac_sha256(master_key, info);
        output.assign(derived.begin(), derived.begin() + std::min(length, HASH_SIZE));
        return output;
    }
    
    size_t out_len = length;
    if (EVP_PKEY_derive(ctx, output.data(), &out_len) <= 0) {
        EVP_PKEY_CTX_free(ctx);
        // Fallback
        Hash derived = hmac_sha256(master_key, info);
        output.assign(derived.begin(), derived.begin() + std::min(length, HASH_SIZE));
        return output;
    }
    
    EVP_PKEY_CTX_free(ctx);
    output.resize(out_len);
    return output;
}

// ============================================================================
// Encoding Functions
// ============================================================================

std::string to_hex(const std::vector<uint8_t>& data) {
    std::stringstream ss;
    ss << std::hex << std::setfill('0');
    for (uint8_t byte : data) {
        ss << std::setw(2) << static_cast<int>(byte);
    }
    return ss.str();
}

std::string to_hex(const Hash& hash) {
    return to_hex(std::vector<uint8_t>(hash.begin(), hash.end()));
}

std::vector<uint8_t> from_hex(const std::string& hex) {
    std::vector<uint8_t> result;
    result.reserve(hex.length() / 2);
    
    for (size_t i = 0; i < hex.length(); i += 2) {
        std::string byte_str = hex.substr(i, 2);
        uint8_t byte = static_cast<uint8_t>(std::stoul(byte_str, nullptr, 16));
        result.push_back(byte);
    }
    
    return result;
}

static const char base64_chars[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

std::string to_base64(const std::vector<uint8_t>& data) {
    std::string result;
    result.reserve(((data.size() + 2) / 3) * 4);
    
    for (size_t i = 0; i < data.size(); i += 3) {
        uint32_t n = static_cast<uint32_t>(data[i]) << 16;
        if (i + 1 < data.size()) n |= static_cast<uint32_t>(data[i + 1]) << 8;
        if (i + 2 < data.size()) n |= static_cast<uint32_t>(data[i + 2]);
        
        result += base64_chars[(n >> 18) & 0x3F];
        result += base64_chars[(n >> 12) & 0x3F];
        result += (i + 1 < data.size()) ? base64_chars[(n >> 6) & 0x3F] : '=';
        result += (i + 2 < data.size()) ? base64_chars[n & 0x3F] : '=';
    }
    
    return result;
}

std::vector<uint8_t> from_base64(const std::string& b64) {
    std::vector<uint8_t> result;
    result.reserve((b64.size() * 3) / 4);
    
    std::vector<int> T(256, -1);
    for (int i = 0; i < 64; i++) {
        T[static_cast<unsigned char>(base64_chars[i])] = i;
    }
    
    int val = 0, valb = -8;
    for (unsigned char c : b64) {
        if (T[c] == -1) break;
        val = (val << 6) + T[c];
        valb += 6;
        if (valb >= 0) {
            result.push_back(static_cast<uint8_t>((val >> valb) & 0xFF));
            valb -= 8;
        }
    }
    
    return result;
}

// ============================================================================
// Serialization
// ============================================================================

std::vector<uint8_t> uint32_to_bytes(uint32_t value) {
    return {
        static_cast<uint8_t>((value >> 24) & 0xFF),
        static_cast<uint8_t>((value >> 16) & 0xFF),
        static_cast<uint8_t>((value >> 8) & 0xFF),
        static_cast<uint8_t>(value & 0xFF)
    };
}

uint32_t bytes_to_uint32(const std::vector<uint8_t>& bytes, size_t offset) {
    if (offset + 4 > bytes.size()) {
        throw std::runtime_error("Not enough bytes for uint32");
    }
    return (static_cast<uint32_t>(bytes[offset]) << 24) |
           (static_cast<uint32_t>(bytes[offset + 1]) << 16) |
           (static_cast<uint32_t>(bytes[offset + 2]) << 8) |
           static_cast<uint32_t>(bytes[offset + 3]);
}

// ============================================================================
// Secure Comparison
// ============================================================================

bool secure_compare(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b) {
    if (a.size() != b.size()) {
        return false;
    }
    
    volatile uint8_t result = 0;
    for (size_t i = 0; i < a.size(); ++i) {
        result |= a[i] ^ b[i];
    }
    
    return result == 0;
}

} // namespace crypto
} // namespace opensse_bench
