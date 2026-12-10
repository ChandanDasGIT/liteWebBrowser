#pragma once

#include "common/historystore.h"

#include <string>
#include <string_view>

// Scripts a tab's page runs for the ad blocker's element hiding, and what a page visit leaves in
// the history.
class BrowserView {
public:
    // A private window's visits are not kept. True when the history changed.
    static bool recordVisit(HistoryStore& history, std::string_view url, std::string_view title, long long now,
                            bool privateWindow);
    static bool recordTitle(HistoryStore& history, std::string_view url, std::string_view title, bool privateWindow);

    // Adds (or replaces) the page's hiding stylesheet. styleId tells the site and generic sheets apart.
    static std::string styleScript(std::string_view styleId, std::string_view css);

    // Returns [classes, ids] of the page's elements, each newline separated (at most a few thousand),
    // for the generic hiding rules.
    static std::string collectClassesAndIdsScript();
};
