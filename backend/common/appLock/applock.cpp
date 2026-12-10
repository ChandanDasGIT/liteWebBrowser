#include "applock.h"

#include "pbkdf2.h"

#include <atomic>
#include <random>

namespace {

constexpr std::size_t kSaltBytes = 16;
constexpr std::size_t kHashBytes = 32;

std::string toHex(const std::uint8_t* data, std::size_t size)
{
    static constexpr char digits[] = "0123456789abcdef";
    std::string out;
    for (std::size_t i = 0; i < size; ++i) {
        out += digits[data[i] >> 4];
        out += digits[data[i] & 15];
    }
    return out;
}

bool fromHex(std::string_view hex, std::string& out)
{
    if (hex.size() % 2 != 0) return false;
    out.clear();
    const auto value = [](char c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (std::size_t i = 0; i < hex.size(); i += 2) {
        const int high = value(hex[i]), low = value(hex[i + 1]);
        if (high < 0 || low < 0) return false;
        out += char(high * 16 + low);
    }
    return true;
}

} // namespace

namespace applock {

Record make(std::string_view password, int iterations)
{
    std::random_device random;
    std::uint8_t salt[kSaltBytes];
    for (auto& byte : salt) byte = std::uint8_t(random() & 0xff);
    const std::string saltBytes(reinterpret_cast<const char*>(salt), kSaltBytes);
    const auto hash = pbkdf2::sha256(password, saltBytes, iterations, kHashBytes);
    return {toHex(salt, kSaltBytes), iterations, toHex(hash.data(), hash.size())};
}

bool verify(std::string_view password, const Record& record)
{
    if (!isSet(record)) return false;
    std::string salt, expected;
    if (!fromHex(record.salt, salt) || !fromHex(record.hash, expected)) return false;
    const auto hash = pbkdf2::sha256(password, salt, record.iterations, expected.size());
    unsigned difference = 0;
    for (std::size_t i = 0; i < hash.size(); ++i) difference |= unsigned(hash[i] ^ std::uint8_t(expected[i]));
    return difference == 0;
}

bool isSet(const Record& record)
{
    std::string bytes;
    return record.iterations >= 1000 && record.iterations <= 10000000 && fromHex(record.salt, bytes) && !bytes.empty()
        && fromHex(record.hash, bytes) && bytes.size() == kHashBytes;
}

namespace {
std::atomic<bool> g_unlocked{false};
}

bool startsLocked(bool lockOn)
{
    const bool locked = lockOn && !g_unlocked.load();
    if (!locked) g_unlocked.store(true);
    return locked;
}

void markUnlocked()
{
    g_unlocked.store(true);
}

} // namespace applock
