#include "chacha20poly1305.h"

#include <cstring>

namespace chacha20poly1305 {

namespace {

constexpr std::uint32_t rotl(std::uint32_t x, int n) { return (x << n) | (x >> (32 - n)); }

std::uint32_t load32(const std::uint8_t* p)
{
    return std::uint32_t(p[0]) | std::uint32_t(p[1]) << 8 | std::uint32_t(p[2]) << 16 | std::uint32_t(p[3]) << 24;
}

void store32(std::uint8_t* p, std::uint32_t v)
{
    for (int i = 0; i < 4; ++i) p[i] = std::uint8_t(v >> (8 * i));
}

void quarterRound(std::uint32_t& a, std::uint32_t& b, std::uint32_t& c, std::uint32_t& d)
{
    a += b; d ^= a; d = rotl(d, 16);
    c += d; b ^= c; b = rotl(b, 12);
    a += b; d ^= a; d = rotl(d, 8);
    c += d; b ^= c; b = rotl(b, 7);
}

Bytes xorStream(const Key& key, std::uint32_t counter, const Nonce& nonce, const std::uint8_t* data, std::size_t size)
{
    Bytes out(data, data + size);
    for (std::size_t offset = 0; offset < size; offset += 64, ++counter) {
        const auto stream = block(key, counter, nonce);
        for (std::size_t i = 0; i < 64 && offset + i < size; ++i) out[offset + i] ^= stream[i];
    }
    return out;
}

// The Poly1305 input of the AEAD: aad, padding, ciphertext, padding, both lengths.
Bytes macData(std::string_view aad, const std::uint8_t* cipher, std::size_t size)
{
    Bytes data(aad.begin(), aad.end());
    data.resize((data.size() + 15) / 16 * 16, 0);
    data.insert(data.end(), cipher, cipher + size);
    data.resize((data.size() + 15) / 16 * 16, 0);
    std::uint8_t lengths[16];
    const std::uint64_t a = aad.size(), c = size;
    for (int i = 0; i < 8; ++i) {
        lengths[i] = std::uint8_t(a >> (8 * i));
        lengths[8 + i] = std::uint8_t(c >> (8 * i));
    }
    data.insert(data.end(), lengths, lengths + 16);
    return data;
}

std::array<std::uint8_t, 32> polyKey(const Key& key, const Nonce& nonce)
{
    const auto first = block(key, 0, nonce);
    std::array<std::uint8_t, 32> out{};
    std::memcpy(out.data(), first.data(), 32);
    return out;
}

} // namespace

std::array<std::uint8_t, 64> block(const Key& key, std::uint32_t counter, const Nonce& nonce)
{
    std::uint32_t state[16] = {0x61707865, 0x3320646e, 0x79622d32, 0x6b206574};
    for (int i = 0; i < 8; ++i) state[4 + i] = load32(key.data() + 4 * i);
    state[12] = counter;
    for (int i = 0; i < 3; ++i) state[13 + i] = load32(nonce.data() + 4 * i);
    std::uint32_t x[16];
    std::memcpy(x, state, sizeof x);
    for (int round = 0; round < 10; ++round) {
        quarterRound(x[0], x[4], x[8], x[12]);
        quarterRound(x[1], x[5], x[9], x[13]);
        quarterRound(x[2], x[6], x[10], x[14]);
        quarterRound(x[3], x[7], x[11], x[15]);
        quarterRound(x[0], x[5], x[10], x[15]);
        quarterRound(x[1], x[6], x[11], x[12]);
        quarterRound(x[2], x[7], x[8], x[13]);
        quarterRound(x[3], x[4], x[9], x[14]);
    }
    std::array<std::uint8_t, 64> out{};
    for (int i = 0; i < 16; ++i) store32(out.data() + 4 * i, x[i] + state[i]);
    return out;
}

// Poly1305 with 26-bit limbs (the usual portable layout).
std::array<std::uint8_t, 16> poly1305(const std::array<std::uint8_t, 32>& key, const Bytes& message)
{
    const std::uint32_t r0 = load32(key.data()) & 0x3ffffff;
    const std::uint32_t r1 = (load32(key.data() + 3) >> 2) & 0x3ffff03;
    const std::uint32_t r2 = (load32(key.data() + 6) >> 4) & 0x3ffc0ff;
    const std::uint32_t r3 = (load32(key.data() + 9) >> 6) & 0x3f03fff;
    const std::uint32_t r4 = (load32(key.data() + 12) >> 8) & 0x00fffff;
    const std::uint32_t s1 = r1 * 5, s2 = r2 * 5, s3 = r3 * 5, s4 = r4 * 5;
    std::uint32_t h0 = 0, h1 = 0, h2 = 0, h3 = 0, h4 = 0;

    for (std::size_t offset = 0; offset < message.size(); offset += 16) {
        std::uint8_t chunk[17] = {};
        const std::size_t n = std::min<std::size_t>(16, message.size() - offset);
        std::memcpy(chunk, message.data() + offset, n);
        chunk[n] = 1;   // the 2^(8n) bit
        h0 += load32(chunk) & 0x3ffffff;
        h1 += (load32(chunk + 3) >> 2) & 0x3ffffff;
        h2 += (load32(chunk + 6) >> 4) & 0x3ffffff;
        h3 += (load32(chunk + 9) >> 6) & 0x3ffffff;
        h4 += (load32(chunk + 12) >> 8) | (std::uint32_t(chunk[16]) << 24);

        const std::uint64_t d0 = std::uint64_t(h0) * r0 + std::uint64_t(h1) * s4 + std::uint64_t(h2) * s3 + std::uint64_t(h3) * s2 + std::uint64_t(h4) * s1;
        std::uint64_t d1 = std::uint64_t(h0) * r1 + std::uint64_t(h1) * r0 + std::uint64_t(h2) * s4 + std::uint64_t(h3) * s3 + std::uint64_t(h4) * s2;
        std::uint64_t d2 = std::uint64_t(h0) * r2 + std::uint64_t(h1) * r1 + std::uint64_t(h2) * r0 + std::uint64_t(h3) * s4 + std::uint64_t(h4) * s3;
        std::uint64_t d3 = std::uint64_t(h0) * r3 + std::uint64_t(h1) * r2 + std::uint64_t(h2) * r1 + std::uint64_t(h3) * r0 + std::uint64_t(h4) * s4;
        std::uint64_t d4 = std::uint64_t(h0) * r4 + std::uint64_t(h1) * r3 + std::uint64_t(h2) * r2 + std::uint64_t(h3) * r1 + std::uint64_t(h4) * r0;

        std::uint32_t carry = std::uint32_t(d0 >> 26); h0 = std::uint32_t(d0) & 0x3ffffff;
        d1 += carry; carry = std::uint32_t(d1 >> 26); h1 = std::uint32_t(d1) & 0x3ffffff;
        d2 += carry; carry = std::uint32_t(d2 >> 26); h2 = std::uint32_t(d2) & 0x3ffffff;
        d3 += carry; carry = std::uint32_t(d3 >> 26); h3 = std::uint32_t(d3) & 0x3ffffff;
        d4 += carry; carry = std::uint32_t(d4 >> 26); h4 = std::uint32_t(d4) & 0x3ffffff;
        h0 += carry * 5; carry = h0 >> 26; h0 &= 0x3ffffff;
        h1 += carry;
    }

    // Full carry, then h mod 2^130-5.
    std::uint32_t carry = h1 >> 26; h1 &= 0x3ffffff;
    h2 += carry; carry = h2 >> 26; h2 &= 0x3ffffff;
    h3 += carry; carry = h3 >> 26; h3 &= 0x3ffffff;
    h4 += carry; carry = h4 >> 26; h4 &= 0x3ffffff;
    h0 += carry * 5; carry = h0 >> 26; h0 &= 0x3ffffff;
    h1 += carry;

    std::uint32_t g0 = h0 + 5; carry = g0 >> 26; g0 &= 0x3ffffff;
    std::uint32_t g1 = h1 + carry; carry = g1 >> 26; g1 &= 0x3ffffff;
    std::uint32_t g2 = h2 + carry; carry = g2 >> 26; g2 &= 0x3ffffff;
    std::uint32_t g3 = h3 + carry; carry = g3 >> 26; g3 &= 0x3ffffff;
    std::uint32_t g4 = h4 + carry - (1u << 26);
    const std::uint32_t mask = (g4 >> 31) - 1;     // all ones when h >= p: take g
    h0 = (h0 & ~mask) | (g0 & mask);
    h1 = (h1 & ~mask) | (g1 & mask);
    h2 = (h2 & ~mask) | (g2 & mask);
    h3 = (h3 & ~mask) | (g3 & mask);
    h4 = (h4 & ~mask) | (g4 & mask);

    // h + s, as 128 bits.
    const std::uint64_t w0 = std::uint64_t(h0 | (h1 << 26)) + load32(key.data() + 16);
    const std::uint64_t w1 = std::uint64_t((h1 >> 6) | (h2 << 20)) + load32(key.data() + 20) + (w0 >> 32);
    const std::uint64_t w2 = std::uint64_t((h2 >> 12) | (h3 << 14)) + load32(key.data() + 24) + (w1 >> 32);
    const std::uint64_t w3 = std::uint64_t((h3 >> 18) | (h4 << 8)) + load32(key.data() + 28) + (w2 >> 32);
    std::array<std::uint8_t, 16> tag{};
    store32(tag.data(), std::uint32_t(w0));
    store32(tag.data() + 4, std::uint32_t(w1));
    store32(tag.data() + 8, std::uint32_t(w2));
    store32(tag.data() + 12, std::uint32_t(w3));
    return tag;
}

Bytes seal(const Key& key, const Nonce& nonce, std::string_view plaintext, std::string_view associatedData)
{
    Bytes out = xorStream(key, 1, nonce, reinterpret_cast<const std::uint8_t*>(plaintext.data()), plaintext.size());
    const auto tag = poly1305(polyKey(key, nonce), macData(associatedData, out.data(), out.size()));
    out.insert(out.end(), tag.begin(), tag.end());
    return out;
}

std::optional<Bytes> open(const Key& key, const Nonce& nonce, const Bytes& sealed, std::string_view associatedData)
{
    if (sealed.size() < 16) return std::nullopt;
    const std::size_t size = sealed.size() - 16;
    const auto tag = poly1305(polyKey(key, nonce), macData(associatedData, sealed.data(), size));
    unsigned difference = 0;
    for (std::size_t i = 0; i < 16; ++i) difference |= unsigned(tag[i] ^ sealed[size + i]);
    if (difference != 0) return std::nullopt;
    return xorStream(key, 1, nonce, sealed.data(), size);
}

} // namespace chacha20poly1305
