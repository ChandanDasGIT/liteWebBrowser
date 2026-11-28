#pragma once

#include <string>
#include <vector>

// "Forgot password": deletes everything LiteWeb keeps about the user, so it starts fresh without
// the lock. The ad blocker's filter lists (public files) are kept.
namespace browserreset {

struct Folders {
    std::string config;     // settings.json
    std::string data;       // tabs, bookmarks, shortcuts, history, passwords, cookies, site data
    std::string cache;      // the web cache
};

// The data folder's entry that survives a reset.
inline constexpr const char* kKeptInData = "filters";

// Every file and folder a reset deletes, in the order it deletes them.
std::vector<std::string> targets(const Folders& folders);

// Deletes them. False if something could not be deleted (it goes on with the rest).
bool run(const Folders& folders);

} // namespace browserreset
