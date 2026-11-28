#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

// ChaCha20-Poly1305 authenticated encryption (RFC 8439), for the saved passwords.
namespace chacha20poly1305 {

using Key = std::array<std::uint8_t, 32>;
using Nonce = std::array<std::uint8_t, 12>;
using Bytes = std::vector<std::uint8_t>;

// The ciphertext followed by the 16-byte tag.
Bytes seal(const Key& key, const Nonce& nonce, std::string_view plaintext, std::string_view associatedData);
// The plaintext, or nothing if the tag does not match (wrong key, or the data was changed).
std::optional<Bytes> open(const Key& key, const Nonce& nonce, const Bytes& sealed, std::string_view associatedData);

// The pieces, for testing against the RFC's examples.
std::array<std::uint8_t, 64> block(const Key& key, std::uint32_t counter, const Nonce& nonce);
std::array<std::uint8_t, 16> poly1305(const std::array<std::uint8_t, 32>& key, const Bytes& message);

} // namespace chacha20poly1305
