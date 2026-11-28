#include "shieldbutton.h"

#include "common/url/urlutils.h"

#include <algorithm>

std::string ShieldButton::siteKey(std::string_view pageUrl)
{
    if (!pageUrl.starts_with("http://") && !pageUrl.starts_with("https://")) return {};
    return urlutils::hostOf(pageUrl);
}

bool ShieldButton::isUp(const std::vector<std::string>& disabledHosts, std::string_view site)
{
    return std::find(disabledHosts.begin(), disabledHosts.end(), site) == disabledHosts.end();
}

bool ShieldButton::setUp(std::vector<std::string>& disabledHosts, std::string_view site, bool up)
{
    if (site.empty()) return false;
    const auto found = std::find(disabledHosts.begin(), disabledHosts.end(), site);
    if (up && found != disabledHosts.end()) {
        disabledHosts.erase(found);
        return true;
    }
    if (!up && found == disabledHosts.end()) {
        disabledHosts.emplace_back(site);
        return true;
    }
    return false;
}

std::string ShieldButton::badgeText(int blocked)
{
    if (blocked <= 0) return {};
    if (blocked > 99) return "99+";
    return std::to_string(blocked);
}
