#include "adblocksettings.h"

namespace {
constexpr long long kRefreshSeconds = 4LL * 24 * 60 * 60;

std::string ago(long long count, const char* unit)
{
    return std::to_string(count) + " " + unit + (count == 1 ? "" : "s") + " ago";
}
} // namespace

const std::vector<AdblockSettings::FilterList>& AdblockSettings::catalog()
{
    // The same base lists Brave and uBlock Origin start with.
    static const std::vector<FilterList> lists{
        {"easylist", "EasyList (ads)", "https://easylist.to/easylist/easylist.txt", true, false},
        {"easyprivacy", "EasyPrivacy (trackers)", "https://easylist.to/easylist/easyprivacy.txt", true, false},
        {"ublock-filters", "uBlock filters", "https://ublockorigin.github.io/uAssets/filters/filters.txt", true, true},
        {"ublock-privacy", "uBlock filters: privacy", "https://ublockorigin.github.io/uAssets/filters/privacy.txt", true, true},
        {"ublock-unbreak", "uBlock filters: unbreak", "https://ublockorigin.github.io/uAssets/filters/unbreak.txt", true, true},
        {"ublock-quick-fixes", "uBlock filters: quick fixes",
         "https://ublockorigin.github.io/uAssets/filters/quick-fixes.txt", true, true},
        {"peter-lowe", "Peter Lowe's ad and tracking servers",
         "https://pgl.yoyo.org/adservers/serverlist.php?hostformat=adblockplus&showintro=0&mimetype=plaintext", true, false},
        {"ublock-annoyances", "uBlock filters: annoyances (cookie notices, pop-ups)",
         "https://ublockorigin.github.io/uAssets/filters/annoyances.txt", false, true},
        {"easylist-cookie", "EasyList Cookie (cookie banners)", "https://secure.fanboy.co.nz/fanboy-cookiemonster.txt", false, false},
    };
    return lists;
}

std::vector<std::string> AdblockSettings::defaultIds()
{
    std::vector<std::string> ids;
    for (const auto& list : catalog())
        if (list.enabledByDefault) ids.emplace_back(list.id);
    return ids;
}

const AdblockSettings::FilterList* AdblockSettings::find(std::string_view id)
{
    for (const auto& list : catalog())
        if (list.id == id) return &list;
    return nullptr;
}

bool AdblockSettings::isTrusted(std::string_view id)
{
    const FilterList* list = find(id);
    return list != nullptr && list->trusted;
}

std::string AdblockSettings::fileName(std::string_view id)
{
    return std::string(id) + ".txt";
}

bool AdblockSettings::isStale(long long updatedAt, long long now)
{
    return updatedAt <= 0 || now - updatedAt >= kRefreshSeconds;
}

std::string AdblockSettings::updatedText(long long updatedAt, long long now)
{
    if (updatedAt <= 0) return "Never updated";
    const long long seconds = now > updatedAt ? now - updatedAt : 0;
    if (seconds < 60) return "Updated just now";
    if (seconds < 3600) return "Updated " + ago(seconds / 60, "minute");
    if (seconds < 86400) return "Updated " + ago(seconds / 3600, "hour");
    return "Updated " + ago(seconds / 86400, "day");
}
