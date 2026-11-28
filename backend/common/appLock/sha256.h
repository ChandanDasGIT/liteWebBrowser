#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

// SHA-256 (FIPS 180-4).
class Sha256 {
public:
    using Digest = std::array<std::uint8_t, 32>;
    static constexpr std::size_t kBlockSize = 64;

    Sha256() { reset(); }
    void reset();
    void update(const std::uint8_t* data, std::size_t size);
    void update(std::string_view text) { update(reinterpret_cast<const std::uint8_t*>(text.data()), text.size()); }
    Digest finish();

    static Digest hash(std::string_view text);

    // The raw state after whole blocks, so HMAC can start from a saved key block.
    std::array<std::uint32_t, 8> state() const noexcept { return m_state; }
    void setState(const std::array<std::uint32_t, 8>& state, std::uint64_t bytesDone) noexcept;

private:
    void compress(const std::uint8_t* block);

    std::array<std::uint32_t, 8> m_state{};
    std::array<std::uint8_t, kBlockSize> m_buffer{};
    std::size_t m_buffered = 0;
    std::uint64_t m_length = 0;      // bytes hashed so far
};
