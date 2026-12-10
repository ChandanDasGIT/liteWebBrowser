#pragma once

#include "common/appLock/applock.h"
#include "topBar/litemodetoggle.h"

#include <string>
#include <string_view>
#include <vector>

// Everything the user can set, kept in one JSON file (settings.json in the config folder).
class AppSettings {
public:
    enum ThemeMode { ThemeSystem = 0, ThemeDark = 1, ThemeLight = 2 };

    static constexpr int kMinVerticalTabsWidth = 180;
    static constexpr int kMaxVerticalTabsWidth = 420;

    struct Values {
        // appearance
        int themeMode = ThemeSystem;
        bool verticalTabs = false;
        bool verticalTabsCollapsed = false;
        bool verticalTabsHoverExpand = true;
        int verticalTabsWidth = 240;
        // search and startup
        int searchEngine = 0;
        bool restoreSession = true;
        bool newTabStats = true;
        // lite mode: level 0 off, 1 medium, 2 text only; lastLevel is what the toggle turns on
        int liteLevel = 0;
        int liteLastLevel = 1;
        bool liteBlockImages = true;       // text level
        bool liteBlockStyles = true;
        bool liteBlockFonts = true;
        bool liteBlockMedia = true;
        bool liteMediumImages = false;     // medium level
        bool liteMediumFonts = false;
        bool liteMediumMedia = true;
        // shields
        bool shieldsEnabled = true;
        std::vector<std::string> shieldsDisabledHosts;
        std::vector<std::string> filterLists;     // enabled list ids (AdblockSettings::catalog)
        long long filtersUpdatedAt = 0;           // seconds since 1970
        std::string scriptletsVersion;            // uBlock Origin release of the scriptlets in use
        long long scriptletsCheckedAt = 0;        // last check for a newer release (seconds since 1970)
        long long blockedTotal = 0;
        // mpv
        std::string mpvProgram = "mpv";
        std::string mpvArgs = "--force-window=immediate";
        // app lock: off while empty
        applock::Record appLock;
        // history: visits older than this many days go (0: kept until cleared)
        int historyMaxAgeDays = 0;
        // passwords: offer to save them when a login form is sent
        bool offerPasswords = true;
        // the bookmarks bar under the toolbar
        bool showBookmarksBar = true;
        // where bookmarks show: 0 the bar under the toolbar, 1 a panel in the vertical tab sidebar
        // (only while vertical tabs are on; else the bar)
        int bookmarksPlace = 0;
        // websites' colours: 0 follow LiteWeb's theme (sites with a dark design use it), 1 always
        // dark (every site recoloured), 2 as each site decides
        int websiteTheme = 0;

        bool operator==(const Values&) const = default;
    };

    // Missing or broken files leave the defaults in place.
    void load(const std::string& path);
    bool save(const std::string& path) const;

    // Puts every value back into its allowed range.
    static void normalize(Values& values);

    // Lite mode as the request filter and the page script see it.
    static LiteModeToggle::Options liteOptions(const Values& values) noexcept;

    // Lite mode set to a level (0 off, 1 medium, 2 text); the last level on is remembered
    // for the toggle.
    static void setLiteLevel(Values& values, int level) noexcept;
    // Off when on; otherwise the last level used.
    static void toggleLite(Values& values) noexcept;

    // The settings pages, in the order the settings tab lists them, and their addresses:
    // page 0 is "browser://settings", the others "browser://settings/<name>".
    static constexpr int kPageCount = 8;
    // The history ages Settings offers, in days (0: forever).
    static constexpr int kHistoryAges[] = {0, 365, 90, 30, 7};
    static std::string pageUrl(int page);
    // The page an address shows; 0 for anything unknown.
    static int pageOfUrl(std::string_view url);

    // The colour scheme websites are told they should use ("dark", "light"), or "" to leave it to
    // them. desktopDark: what the desktop says, if anything (it counts as dark when it says nothing).
    static std::string websiteScheme(const Values& values, bool desktopDark) noexcept;

    // System mode follows the desktop; the desktop not saying anything counts as dark.
    static bool resolveDark(int themeMode, bool systemDark) noexcept;

    Values values;
};
