#pragma once

#include <string>
#include <string_view>
#include <vector>

// The shield next to the url bar: Shields up or down per site, and the blocked count badge.
class ShieldButton {
public:
    // The key a site's setting is stored under: its host without "www.". Empty for non-web pages.
    static std::string siteKey(std::string_view pageUrl);

    static bool isUp(const std::vector<std::string>& disabledHosts, std::string_view site);
    // Adds or removes the site from the "Shields down" list. True if the list changed.
    static bool setUp(std::vector<std::string>& disabledHosts, std::string_view site, bool up);

    // "" for 0, "7", "99+" for anything above 99.
    static std::string badgeText(int blocked);
};
