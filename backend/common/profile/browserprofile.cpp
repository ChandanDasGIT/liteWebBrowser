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

namespace {

bool isOrUnder(std::string_view host, std::string_view domain)
{
    if (host == domain) return true;
    return host.size() > domain.size() && host.ends_with(domain) && host[host.size() - domain.size() - 1] == '.';
}

} // namespace

std::string BrowserProfile::userAgentForHost(std::string_view host, std::string_view engineUserAgent)
{
    if (host == "accounts.google.com")
        return "Mozilla/5.0 (X11; Linux x86_64; rv:149.0) Gecko/20100101 Firefox/149.0";
    if (isOrUnder(host, "youtube.com") || isOrUnder(host, "googlevideo.com"))
        return std::string(engineUserAgent);
    return {};
}

std::string BrowserProfile::sessionPath(std::string_view dataFolder, bool privateWindow)
{
    if (privateWindow) return {};
    return std::string(dataFolder) + "/session.json";
}

std::string BrowserProfile::windowTitle(std::string_view pageTitle, bool privateWindow)
{
    return std::string(pageTitle) + (privateWindow ? " – LiteWeb (Private)" : " – LiteWeb");
}
