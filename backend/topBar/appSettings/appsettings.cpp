#include "appsettings.h"

#include "common/persistence/textfile.h"
#include "topBar/appSettings/adblocksettings.h"
#include "tabBar/tabbar.h"
#include "topBar/urlbar.h"

#include <algorithm>
#include <nlohmann/json.hpp>

namespace {

template <typename T>
void read(const nlohmann::json& json, const char* key, T& value)
{
    const auto found = json.find(key);
    if (found == json.end()) return;
    try {
        value = found->get<T>();
    } catch (const nlohmann::json::exception&) {
        // wrong type in the file: keep the default
    }
}

} // namespace

void AppSettings::load(const std::string& path)
{
    Values loaded;
    loaded.filterLists = AdblockSettings::defaultIds();

    if (const auto text = textfile::read(path)) {
        const nlohmann::json json = nlohmann::json::parse(*text, nullptr, false);
        if (json.is_object()) {
            read(json, "themeMode", loaded.themeMode);
            read(json, "verticalTabs", loaded.verticalTabs);
            read(json, "verticalTabsCollapsed", loaded.verticalTabsCollapsed);
            read(json, "verticalTabsHoverExpand", loaded.verticalTabsHoverExpand);
            read(json, "verticalTabsWidth", loaded.verticalTabsWidth);
            read(json, "searchEngine", loaded.searchEngine);
            read(json, "restoreSession", loaded.restoreSession);
            read(json, "newTabStats", loaded.newTabStats);
            bool oldLiteMode = false;            // before levels: on meant text only
            read(json, "liteMode", oldLiteMode);
            if (oldLiteMode) loaded.liteLevel = loaded.liteLastLevel = 2;
            read(json, "liteLevel", loaded.liteLevel);
            read(json, "liteLastLevel", loaded.liteLastLevel);
            read(json, "liteBlockImages", loaded.liteBlockImages);
            read(json, "liteBlockStyles", loaded.liteBlockStyles);
            read(json, "liteBlockFonts", loaded.liteBlockFonts);
            read(json, "liteBlockMedia", loaded.liteBlockMedia);
            read(json, "liteMediumImages", loaded.liteMediumImages);
            read(json, "liteMediumFonts", loaded.liteMediumFonts);
            read(json, "liteMediumMedia", loaded.liteMediumMedia);
            read(json, "shieldsEnabled", loaded.shieldsEnabled);
            read(json, "shieldsDisabledHosts", loaded.shieldsDisabledHosts);
            read(json, "filterLists", loaded.filterLists);
            read(json, "filtersUpdatedAt", loaded.filtersUpdatedAt);
            read(json, "scriptletsVersion", loaded.scriptletsVersion);
            read(json, "scriptletsCheckedAt", loaded.scriptletsCheckedAt);
            read(json, "blockedTotal", loaded.blockedTotal);
            read(json, "mpvProgram", loaded.mpvProgram);
            read(json, "mpvArgs", loaded.mpvArgs);
            read(json, "appLockSalt", loaded.appLock.salt);
            read(json, "appLockIterations", loaded.appLock.iterations);
            read(json, "appLockHash", loaded.appLock.hash);
            read(json, "historyMaxAgeDays", loaded.historyMaxAgeDays);
            read(json, "offerPasswords", loaded.offerPasswords);
            read(json, "showBookmarksBar", loaded.showBookmarksBar);
            read(json, "bookmarksPlace", loaded.bookmarksPlace);
            read(json, "websiteTheme", loaded.websiteTheme);
        }
    }
    normalize(loaded);
    values = std::move(loaded);
}

bool AppSettings::save(const std::string& path) const
{
    const nlohmann::json json{
        {"themeMode", values.themeMode},
        {"verticalTabs", values.verticalTabs},
        {"verticalTabsCollapsed", values.verticalTabsCollapsed},
        {"verticalTabsHoverExpand", values.verticalTabsHoverExpand},
        {"verticalTabsWidth", values.verticalTabsWidth},
        {"searchEngine", values.searchEngine},
        {"restoreSession", values.restoreSession},
        {"newTabStats", values.newTabStats},
        {"liteLevel", values.liteLevel},
        {"liteLastLevel", values.liteLastLevel},
        {"liteBlockImages", values.liteBlockImages},
        {"liteBlockStyles", values.liteBlockStyles},
        {"liteBlockFonts", values.liteBlockFonts},
        {"liteBlockMedia", values.liteBlockMedia},
        {"liteMediumImages", values.liteMediumImages},
        {"liteMediumFonts", values.liteMediumFonts},
        {"liteMediumMedia", values.liteMediumMedia},
        {"shieldsEnabled", values.shieldsEnabled},
        {"shieldsDisabledHosts", values.shieldsDisabledHosts},
        {"filterLists", values.filterLists},
        {"filtersUpdatedAt", values.filtersUpdatedAt},
        {"scriptletsVersion", values.scriptletsVersion},
        {"scriptletsCheckedAt", values.scriptletsCheckedAt},
        {"blockedTotal", values.blockedTotal},
        {"mpvProgram", values.mpvProgram},
        {"mpvArgs", values.mpvArgs},
        {"historyMaxAgeDays", values.historyMaxAgeDays},
        {"offerPasswords", values.offerPasswords},
        {"showBookmarksBar", values.showBookmarksBar},
        {"bookmarksPlace", values.bookmarksPlace},
        {"websiteTheme", values.websiteTheme},
    };
    nlohmann::json out = json;
    if (applock::isSet(values.appLock)) {
        out["appLockSalt"] = values.appLock.salt;
        out["appLockIterations"] = values.appLock.iterations;
        out["appLockHash"] = values.appLock.hash;
    }
    return textfile::writeAtomic(path, out.dump(2) + "\n");
}

void AppSettings::normalize(Values& values)
{
    values.themeMode = std::clamp(values.themeMode, int(ThemeSystem), int(ThemeLight));
    values.verticalTabsWidth = std::clamp(values.verticalTabsWidth, kMinVerticalTabsWidth, kMaxVerticalTabsWidth);
    values.searchEngine = std::clamp(values.searchEngine, 0, int(UrlBar::searchEngines().size()) - 1);
    values.liteLevel = std::clamp(values.liteLevel, 0, 2);
    values.liteLastLevel = std::clamp(values.liteLastLevel, 1, 2);
    values.blockedTotal = std::max(0LL, values.blockedTotal);
    if (values.mpvProgram.empty()) values.mpvProgram = "mpv";
    // A broken or partial lock record (a hand edit) counts as no lock.
    if (!applock::isSet(values.appLock)) values.appLock = {};
    values.bookmarksPlace = std::clamp(values.bookmarksPlace, 0, 1);
    values.websiteTheme = std::clamp(values.websiteTheme, 0, 2);
    if (std::find(std::begin(kHistoryAges), std::end(kHistoryAges), values.historyMaxAgeDays) == std::end(kHistoryAges))
        values.historyMaxAgeDays = 0;

    // Unknown list ids (from an older version) are dropped.
    std::erase_if(values.filterLists, [](const std::string& id) { return AdblockSettings::find(id) == nullptr; });
    std::sort(values.shieldsDisabledHosts.begin(), values.shieldsDisabledHosts.end());
    values.shieldsDisabledHosts.erase(std::unique(values.shieldsDisabledHosts.begin(), values.shieldsDisabledHosts.end()),
                                      values.shieldsDisabledHosts.end());
}

LiteModeToggle::Options AppSettings::liteOptions(const Values& values) noexcept
{
    LiteModeToggle::Options options;
    options.level = LiteModeToggle::toLevel(values.liteLevel);
    options.textImages = values.liteBlockImages;
    options.textStyles = values.liteBlockStyles;
    options.textFonts = values.liteBlockFonts;
    options.textMedia = values.liteBlockMedia;
    options.mediumImages = values.liteMediumImages;
    options.mediumFonts = values.liteMediumFonts;
    options.mediumMedia = values.liteMediumMedia;
    return options;
}

void AppSettings::setLiteLevel(Values& values, int level) noexcept
{
    values.liteLevel = std::clamp(level, 0, 2);
    if (values.liteLevel > 0) values.liteLastLevel = values.liteLevel;
}

void AppSettings::toggleLite(Values& values) noexcept
{
    setLiteLevel(values, values.liteLevel > 0 ? 0 : values.liteLastLevel);
}

namespace {
constexpr std::string_view kPageNames[AppSettings::kPageCount] = {"", "search", "shields", "lite", "mpv", "shortcuts", "lock", "history"};
}

std::string AppSettings::pageUrl(int page)
{
    std::string url(TabBar::kSettingsUrl);
    if (page > 0 && page < kPageCount) url += "/" + std::string(kPageNames[page]);
    return url;
}

int AppSettings::pageOfUrl(std::string_view url)
{
    if (!TabBar::isSettingsPage(url) || url.size() <= TabBar::kSettingsUrl.size()) return 0;
    const std::string_view name = url.substr(TabBar::kSettingsUrl.size() + 1);
    for (int page = 1; page < kPageCount; ++page)
        if (name == kPageNames[page]) return page;
    return 0;
}

std::string AppSettings::websiteScheme(const Values& values, bool desktopDark) noexcept
{
    switch (values.websiteTheme) {
    case 1: return "dark";
    case 2: return {};
    default: return resolveDark(values.themeMode, desktopDark) ? "dark" : "light";
    }
}

bool AppSettings::resolveDark(int themeMode, bool systemDark) noexcept
{
    if (themeMode == ThemeDark) return true;
    if (themeMode == ThemeLight) return false;
    return systemDark;
}
