#pragma once

#include <string>
#include <string_view>

// Scripts a tab's page runs for the ad blocker's element hiding.
class BrowserView {
public:
    // Adds (or replaces) the page's hiding stylesheet. styleId tells the site and generic sheets apart.
    static std::string styleScript(std::string_view styleId, std::string_view css);

    // Returns [classes, ids] of the page's elements, each newline separated (at most a few thousand),
    // for the generic hiding rules.
    static std::string collectClassesAndIdsScript();
};
