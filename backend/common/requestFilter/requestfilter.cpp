#include "requestfilter.h"

#include "common/url/urlutils.h"

void RequestFilter::setShields(bool enabled, const std::vector<std::string>& disabledHosts)
{
    m_shieldsEnabled = enabled;
    m_disabledHosts = std::unordered_set<std::string>(disabledHosts.begin(), disabledHosts.end());
}

RequestFilter::Verdict RequestFilter::check(const Request& request) const
{
    // Only web requests are filtered (never the browser's own pages, files or data: urls).
    if (!request.url.starts_with("http://") && !request.url.starts_with("https://")
        && !request.url.starts_with("ws://") && !request.url.starts_with("wss://"))
        return Verdict::Allow;

    // The page itself always loads; only what it pulls in is filtered.
    if (request.type == ResourceType::MainFrame) return Verdict::Allow;

    if (LiteModeToggle::blocks(request.type, m_lite)) return Verdict::BlockLite;

    if (m_engine != nullptr && shieldsUpFor(request.firstPartyUrl)
        && m_engine->shouldBlock(request.url, request.firstPartyUrl, request.type))
        return Verdict::BlockAd;

    return Verdict::Allow;
}

bool RequestFilter::shieldsUpFor(std::string_view pageUrl) const
{
    if (!m_shieldsEnabled) return false;
    const std::string host = urlutils::hostOf(pageUrl);
    return host.empty() || !m_disabledHosts.contains(host);
}

std::string RequestFilter::cosmeticCss(std::string_view pageUrl) const
{
    if (m_engine == nullptr || !shieldsUpFor(pageUrl)) return {};
    return m_engine->cosmeticCss(pageUrl);
}

std::string RequestFilter::genericCss(std::string_view pageUrl, std::string_view classes, std::string_view ids) const
{
    if (m_engine == nullptr || !shieldsUpFor(pageUrl)) return {};
    return m_engine->genericCss(pageUrl, classes, ids);
}
