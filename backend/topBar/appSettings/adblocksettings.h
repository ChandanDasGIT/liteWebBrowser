#pragma once

#include <string>
#include <string_view>
#include <vector>

// The filter lists the ad blocker can use, and when they need downloading again.
class AdblockSettings {
public:
    struct FilterList {
        std::string_view id;
        std::string_view name;
        std::string_view url;
        bool enabledByDefault;
        // uBlock Origin's own lists: their rules may use uBlock's trusted scriptlets.
        bool trusted;
    };

    static const std::vector<FilterList>& catalog();
    static std::vector<std::string> defaultIds();
    static const FilterList* find(std::string_view id);
    // False for a list that is not in the catalog.
    static bool isTrusted(std::string_view id);

    // Where a list is kept inside the filters folder: "<id>.txt".
    static std::string fileName(std::string_view id);

    // Lists are refreshed every four days.
    static bool isStale(long long updatedAt, long long now);

    // "Updated 3 hours ago", "Never updated".
    static std::string updatedText(long long updatedAt, long long now);
};
