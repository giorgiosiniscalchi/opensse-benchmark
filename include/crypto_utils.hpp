#ifndef OPENSSE_CRYPTO_UTILS_HPP
#define OPENSSE_CRYPTO_UTILS_HPP

#include <vector>
#include <string>
#include <cstdint>
#include <array>

namespace opensse_bench {
namespace crypto {

// Key sizes
constexpr size_t KEY_SIZE = 32;      // 256 bits
constexpr size_t IV_SIZE = 12;       // 96 bits for GCM
constexpr size_t TAG_SIZE = 16;      // 128 bits for GCM
constexpr size_t HASH_SIZE = 32;     // SHA-256 output

// Type aliases
using Key = std::array<uint8_t, KEY_SIZE>;
using Hash = std::array<uint8_t, HASH_SIZE>;

/**
 * Generate cryptographically secure random bytes
 * @param length Number of bytes to generate
 * @return Vector of random bytes
 */
std::vector<uint8_t> random_bytes(size_t length);

/**
 * Generate a random key
 * @return 256-bit random key
 */
Key random_key();

/**
 * HMAC-SHA256
 * @param key HMAC key
 * @param message Message to authenticate
 * @return 256-bit MAC
 */
Hash hmac_sha256(const std::vector<uint8_t>& key, const std::string& message);
Hash hmac_sha256(const Key& key, const std::string& message);

/**
 * SHA-256 hash
 * @param data Data to hash
 * @return 256-bit hash
 */
Hash sha256(const std::vector<uint8_t>& data);
Hash sha256(const std::string& data);

/**
 * PRF (Pseudo-Random Function) using HMAC-SHA256
 * @param key PRF key
 * @param input Input string
 * @return PRF output as hex string
 */
std::string prf(const Key& key, const std::string& input);

/**
 * PRF with binary output
 * @param key PRF key
 * @param input Input string
 * @return PRF output as bytes
 */
std::vector<uint8_t> prf_bytes(const Key& key, const std::string& input);

/**
 * AES-256-GCM encryption
 * @param key Encryption key (32 bytes)
 * @param plaintext Data to encrypt
 * @param aad Additional authenticated data (optional)
 * @return IV || ciphertext || tag
 */
std::vector<uint8_t> aes_gcm_encrypt(
    const Key& key,
    const std::vector<uint8_t>& plaintext,
    const std::vector<uint8_t>& aad = {}
);

/**
 * AES-256-GCM decryption
 * @param key Encryption key (32 bytes)
 * @param ciphertext IV || ciphertext || tag
 * @param aad Additional authenticated data (optional)
 * @return Decrypted plaintext
 * @throws std::runtime_error if authentication fails
 */
std::vector<uint8_t> aes_gcm_decrypt(
    const Key& key,
    const std::vector<uint8_t>& ciphertext,
    const std::vector<uint8_t>& aad = {}
);

/**
 * Derive subkey using HKDF
 * @param master_key Master key
 * @param info Context string
 * @param length Output length in bytes
 * @return Derived key bytes
 */
std::vector<uint8_t> derive_key(
    const Key& master_key,
    const std::string& info,
    size_t length = KEY_SIZE
);

/**
 * Hex encoding
 * @param data Binary data
 * @return Hexadecimal string
 */
std::string to_hex(const std::vector<uint8_t>& data);
std::string to_hex(const Hash& hash);

/**
 * Hex decoding
 * @param hex Hexadecimal string
 * @return Binary data
 */
std::vector<uint8_t> from_hex(const std::string& hex);

/**
 * Base64 encoding
 * @param data Binary data
 * @return Base64 string
 */
std::string to_base64(const std::vector<uint8_t>& data);

/**
 * Base64 decoding
 * @param b64 Base64 string
 * @return Binary data
 */
std::vector<uint8_t> from_base64(const std::string& b64);

/**
 * Serialize uint32 to bytes (big-endian)
 */
std::vector<uint8_t> uint32_to_bytes(uint32_t value);

/**
 * Deserialize bytes to uint32 (big-endian)
 */
uint32_t bytes_to_uint32(const std::vector<uint8_t>& bytes, size_t offset = 0);

/**
 * Constant-time comparison (prevents timing attacks)
 */
bool secure_compare(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b);

} // namespace crypto
} // namespace opensse_bench

#endif // OPENSSE_CRYPTO_UTILS_HPP
