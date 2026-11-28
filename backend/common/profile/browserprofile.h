#pragma once

#include <string>
#include <string_view>

// Settings of the browsing profile that every tab shares (cookies, cache, user agent).
class BrowserProfile {
public:
    static constexpr std::string_view kStorageName = "Default";

    // The engine's default user agent names "QtWebEngine/x.y". Some sites (Google sign-in among them)
    // refuse such browsers, so that word is taken out; the rest is the plain Chrome string.
    static std::string cleanUserAgent(std::string_view userAgent);
};
