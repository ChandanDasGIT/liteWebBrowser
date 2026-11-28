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
