#include "browserprofile.h"

std::string BrowserProfile::cleanUserAgent(std::string_view userAgent)
{
    std::string out(userAgent);
    const auto start = out.find("QtWebEngine/");
    if (start == std::string::npos) return out;

    auto end = out.find(' ', start);
    if (end == std::string::npos) {
        end = out.size();
        // No space after it: drop the space before it instead.
        if (start > 0 && out[start - 1] == ' ') return out.erase(start - 1);
        return out.erase(start);
    }
    return out.erase(start, end - start + 1);
}

std::string_view BrowserProfile::userAgentForHost(std::string_view host)
{
    if (host == "accounts.google.com")
        return "Mozilla/5.0 (X11; Linux x86_64; rv:149.0) Gecko/20100101 Firefox/149.0";
    return {};
}
