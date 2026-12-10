#pragma once

#include <string>
#include <string_view>

// The password that opens the app: only a salted PBKDF2-SHA256 hash of it is kept (in settings.json).
// Deleting the record from settings.json turns the lock off, which is how a forgotten password is reset.
namespace applock {

struct Record {
    std::string salt;        // hex
    int iterations = 0;
    std::string hash;        // hex
    bool operator==(const Record&) const = default;
};

// About a third of a second on a desktop: slow for guessing, quick enough to unlock.
constexpr int kIterations = 600000;

// A new record with a fresh random salt.
Record make(std::string_view password, int iterations = kIterations);
// Same time whatever the mismatch, so the time taken tells nothing.
bool verify(std::string_view password, const Record& record);
// A record with a salt, a hash and a sane number of rounds.
bool isSet(const Record& record);

// The lock is asked once per run: once a window opened unlocked, or the password was right, later
// windows start unlocked (also when the lock was turned on in between).
bool startsLocked(bool lockOn);
void markUnlocked();

} // namespace applock
