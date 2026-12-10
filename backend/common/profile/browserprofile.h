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

    // The agent a request to this host must carry instead of the profile's; empty for every other
    // host, which keeps the profile's agent.
    // - Google sign-in refuses the cleaned Chromium agent ("browser may not be secure") but takes a
    //   Firefox one.
    // - YouTube and its video servers stop sending video after a seek unless the agent names
    //   QtWebEngine, so they get the engine's own agent back.
    static std::string userAgentForHost(std::string_view host, std::string_view engineUserAgent);

    // A private window keeps nothing after it closes: it has no session file ("" here).
    static std::string sessionPath(std::string_view dataFolder, bool privateWindow);
    static std::string windowTitle(std::string_view pageTitle, bool privateWindow);
};
