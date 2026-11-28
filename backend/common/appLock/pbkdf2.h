#pragma once

#include "sha256.h"

#include <cstdint>
#include <string_view>
#include <vector>

// HMAC-SHA256 (RFC 2104) and PBKDF2 with HMAC-SHA256 (RFC 8018).
namespace pbkdf2 {

Sha256::Digest hmacSha256(std::string_view key, std::string_view message);

std::vector<std::uint8_t> sha256(std::string_view password, std::string_view salt, int iterations, std::size_t length);

} // namespace pbkdf2
