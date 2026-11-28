#include "urlbar.h"

#include "common/url/urlutils.h"

#include <algorithm>

const std::vector<UrlBar::SearchEngine>& UrlBar::searchEngines()
{
    static const std::vector<SearchEngine> engines{
        {"DuckDuckGo", "https://duckduckgo.com/?q=%s"},
        {"Brave Search", "https://search.brave.com/search?q=%s"},
        {"Google", "https://www.google.com/search?q=%s"},
        {"Startpage", "https://www.startpage.com/do/search?q=%s"},
        {"Bing", "https://www.bing.com/search?q=%s"},
        {"Ecosia", "https://www.ecosia.org/search?q=%s"},
    };
    return engines;
}

UrlBar::UrlBar(int searchEngine)
{
    setSearchEngine(searchEngine);
}

void UrlBar::setSearchEngine(int index)
{
    m_searchEngine = std::clamp(index, 0, int(searchEngines().size()) - 1);
}

std::string UrlBar::resolve(std::string_view input) const
{
    const std::string text = urlutils::trim(input);
    if (text.empty()) return {};
    if (urlutils::hasScheme(text)) return text;

    if (urlutils::looksLikeHost(text)) {
        // Local addresses rarely have certificates; everything else goes over https.
        const bool local = text.starts_with("localhost") || text.starts_with("127.") || text.starts_with("192.168.")
            || text.starts_with("10.");
        return (local ? "http://" : "https://") + text;
    }
    return searchUrl(text);
}

std::string UrlBar::searchUrl(std::string_view query) const
{
    std::string url(searchEngines()[static_cast<std::size_t>(m_searchEngine)].searchTemplate);
    const auto slot = url.find("%s");
    url.replace(slot, 2, urlutils::encodeQuery(urlutils::trim(query)));
    return url;
}

std::string UrlBar::searchLabel(std::string_view query) const
{
    constexpr std::size_t kMaxLength = 28;
    std::string shown = urlutils::trim(query);
    for (auto& c : shown)
        if (c == '\n' || c == '\r' || c == '\t') c = ' ';
    if (shown.size() > kMaxLength) {
        std::size_t cut = kMaxLength;
        while (cut > 0 && (static_cast<unsigned char>(shown[cut]) & 0xC0) == 0x80) --cut;   // not inside a UTF-8 letter
        shown = shown.substr(0, cut) + "\u2026";
    }
    const auto& engine = searchEngines()[static_cast<std::size_t>(m_searchEngine)];
    return "Search " + std::string(engine.name) + " for \u201C" + shown + "\u201D";
}

std::string UrlBar::displayText(std::string_view url)
{
    if (url.empty() || url == "about:blank") return {};

    std::string text(url);
    if (text.starts_with("https://")) text.erase(0, 8);
    if (text.starts_with("www.")) text.erase(0, 4);

    // A bare host keeps no trailing slash: "example.com/" -> "example.com".
    if (!text.empty() && text.back() == '/' && text.find('/') == text.size() - 1) text.pop_back();
    return text;
}
