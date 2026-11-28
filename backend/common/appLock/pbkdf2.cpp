#include "pbkdf2.h"

#include <algorithm>
#include <array>

namespace {

// The HMAC key turned into the inner and outer hash states, so every round costs two blocks.
struct Keyed {
    std::array<std::uint32_t, 8> inner{};
    std::array<std::uint32_t, 8> outer{};
};

Keyed keyed(std::string_view key)
{
    std::array<std::uint8_t, Sha256::kBlockSize> block{};
    if (key.size() > Sha256::kBlockSize) {
        const Sha256::Digest digest = Sha256::hash(key);
        std::copy(digest.begin(), digest.end(), block.begin());
    } else {
        std::copy(key.begin(), key.end(), block.begin());
    }
    std::array<std::uint8_t, Sha256::kBlockSize> pad{};
    Keyed out;
    Sha256 sha;
    for (std::size_t i = 0; i < pad.size(); ++i) pad[i] = block[i] ^ 0x36;
    sha.update(pad.data(), pad.size());
    out.inner = sha.state();
    sha.reset();
    for (std::size_t i = 0; i < pad.size(); ++i) pad[i] = block[i] ^ 0x5c;
    sha.update(pad.data(), pad.size());
    out.outer = sha.state();
    return out;
}

Sha256::Digest mac(const Keyed& key, const std::uint8_t* data, std::size_t size)
{
    Sha256 sha;
    sha.setState(key.inner, Sha256::kBlockSize);
    sha.update(data, size);
    const Sha256::Digest inner = sha.finish();
    sha.setState(key.outer, Sha256::kBlockSize);
    sha.update(inner.data(), inner.size());
    return sha.finish();
}

} // namespace

namespace pbkdf2 {

Sha256::Digest hmacSha256(std::string_view key, std::string_view message)
{
    return mac(keyed(key), reinterpret_cast<const std::uint8_t*>(message.data()), message.size());
}

std::vector<std::uint8_t> sha256(std::string_view password, std::string_view salt, int iterations, std::size_t length)
{
    const Keyed key = keyed(password);
    std::vector<std::uint8_t> out;
    out.reserve(length);
    std::vector<std::uint8_t> first(salt.begin(), salt.end());
    first.resize(salt.size() + 4);
    for (std::uint32_t blockIndex = 1; out.size() < length; ++blockIndex) {
        for (int i = 0; i < 4; ++i) first[salt.size() + std::size_t(i)] = std::uint8_t(blockIndex >> (24 - 8 * i));
        Sha256::Digest u = mac(key, first.data(), first.size());
        Sha256::Digest t = u;
        for (int round = 1; round < iterations; ++round) {
            u = mac(key, u.data(), u.size());
            for (std::size_t i = 0; i < t.size(); ++i) t[i] ^= u[i];
        }
        const std::size_t take = std::min(t.size(), length - out.size());
        out.insert(out.end(), t.begin(), t.begin() + long(take));
    }
    return out;
}

} // namespace pbkdf2
