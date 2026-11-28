#pragma once

#include <string>
#include <string_view>
#include <vector>

// What the url bar does with typed text, and how it shows a page's address.
class UrlBar {
public:
    struct SearchEngine {
        std::string_view name;
        std::string_view searchTemplate;   // "%s" is replaced by the encoded query
    };
    static const std::vector<SearchEngine>& searchEngines();

    explicit UrlBar(int searchEngine = 0);

    // Typed text -> the URL to load:
    //   "https://x.org/a"   as typed
    //   "example.com/a"     https://example.com/a
    //   "localhost:3000"    http://localhost:3000
    //   "how to cook rice"  the search engine
    // Empty input gives an empty string (nothing to load).
    std::string resolve(std::string_view input) const;

    // The search engine's results page for a query.
    std::string searchUrl(std::string_view query) const;
    // The menu text for searching a selection: Search DuckDuckGo for "first words…".
    std::string searchLabel(std::string_view query) const;

    // A page address as the bar shows it while not editing:
    //   "https://example.com/"     example.com
    //   "https://example.com/a?b"  example.com/a?b
    //   "about:blank"              (empty, so the placeholder shows)
    static std::string displayText(std::string_view url);

    int searchEngine() const noexcept { return m_searchEngine; }
    void setSearchEngine(int index);

private:
    int m_searchEngine = 0;
};
