#include "appSettingsWrap.h"

#include "topBar/urlbar.h"
#include "qtConvert.h"

#include <QCoreApplication>
#include <QDir>
#include <QGuiApplication>
#include <QJSEngine>
#include <QStandardPaths>
#include <QStyleHints>
#include <thread>

namespace {

bool sameLite(const AppSettings::Values& a, const AppSettings::Values& b)
{
    return a.liteLevel == b.liteLevel && a.liteBlockImages == b.liteBlockImages && a.liteBlockStyles == b.liteBlockStyles
        && a.liteBlockFonts == b.liteBlockFonts && a.liteBlockMedia == b.liteBlockMedia
        && a.liteMediumImages == b.liteMediumImages && a.liteMediumFonts == b.liteMediumFonts
        && a.liteMediumMedia == b.liteMediumMedia;
}

bool sameShields(const AppSettings::Values& a, const AppSettings::Values& b)
{
    return a.shieldsEnabled == b.shieldsEnabled && a.shieldsDisabledHosts == b.shieldsDisabledHosts;
}

// Everything but the counters, which change too often to re-run every binding.
bool sameExceptCounters(AppSettings::Values a, AppSettings::Values b)
{
    a.blockedTotal = b.blockedTotal = 0;
    a.filtersUpdatedAt = b.filtersUpdatedAt = 0;
    return a == b;
}

} // namespace

AppSettingsWrap* AppSettingsWrap::instance()
{
    // Lives as long as the program: the web profile and request filter read it until the end.
    static AppSettingsWrap* settings = new AppSettingsWrap;
    return settings;
}

AppSettingsWrap* AppSettingsWrap::create(QQmlEngine*, QJSEngine*)
{
    AppSettingsWrap* settings = instance();
    QJSEngine::setObjectOwnership(settings, QJSEngine::CppOwnership);
    return settings;
}

AppSettingsWrap::AppSettingsWrap(QObject* parent)
    : QObject(parent)
    , m_path(QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation) + "/settings.json")
{
    m_settings.load(m_path.toStdString());

    m_saveTimer.setSingleShot(true);
    m_saveTimer.setInterval(800);
    connect(&m_saveTimer, &QTimer::timeout, this, &AppSettingsWrap::save);
    connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, this, &AppSettingsWrap::save);

    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, &AppSettingsWrap::updateDark);
    updateDark();
}

QString AppSettingsWrap::dataFolder()
{
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(folder);
    return folder;
}

QUrl AppSettingsWrap::pageUrl(int page) const
{
    return qtconvert::toQUrl(AppSettings::pageUrl(page));
}

int AppSettingsWrap::pageOfUrl(const QUrl& url) const
{
    return AppSettings::pageOfUrl(qtconvert::toStd(url));
}

QStringList AppSettingsWrap::searchEngineNames() const
{
    QStringList names;
    for (const auto& engine : UrlBar::searchEngines())
        names.push_back(QString::fromUtf8(engine.name.data(), qsizetype(engine.name.size())));
    return names;
}

QStringList AppSettingsWrap::liteLevelNames() const
{
    QStringList names;
    for (int level = 0; level <= 2; ++level)
        names.push_back(QString::fromStdString(LiteModeToggle::levelName(LiteModeToggle::toLevel(level))));
    return names;
}

template <typename Change>
void AppSettingsWrap::update(Change change)
{
    AppSettings::Values next = m_settings.values;
    change(next);
    AppSettings::normalize(next);

    const AppSettings::Values before = m_settings.values;
    m_settings.values = std::move(next);
    const AppSettings::Values& now = m_settings.values;

    bool any = false;
    if (!sameExceptCounters(before, now)) {
        any = true;
        emit changed();
    }
    if (!sameLite(before, now)) emit liteChanged();
    if (!sameShields(before, now)) emit shieldsChanged();
    if (before.filterLists != now.filterLists) emit filterListsChanged();
    if (before.blockedTotal != now.blockedTotal) {
        any = true;
        emit blockedTotalChanged();
    }
    if (before.filtersUpdatedAt != now.filtersUpdatedAt) any = true;
    if (before.themeMode != now.themeMode) updateDark();
    if (any) scheduleSave();
}

void AppSettingsWrap::updateDark()
{
    const bool systemDark = QGuiApplication::styleHints()->colorScheme() != Qt::ColorScheme::Light;
    const bool dark = AppSettings::resolveDark(values().themeMode, systemDark);
    if (dark == m_dark) return;
    m_dark = dark;
    emit darkThemeChanged();
}

void AppSettingsWrap::scheduleSave()
{
    m_saveTimer.start();
}

void AppSettingsWrap::save()
{
    m_saveTimer.stop();
    m_settings.save(m_path.toStdString());
}

// ---------------------------------------------------------------- setters

void AppSettingsWrap::setThemeMode(int mode) { update([&](auto& v) { v.themeMode = mode; }); }
void AppSettingsWrap::setVerticalTabs(bool on) { update([&](auto& v) { v.verticalTabs = on; }); }
void AppSettingsWrap::setVerticalTabsCollapsed(bool on) { update([&](auto& v) { v.verticalTabsCollapsed = on; }); }
void AppSettingsWrap::setVerticalTabsHoverExpand(bool on) { update([&](auto& v) { v.verticalTabsHoverExpand = on; }); }
void AppSettingsWrap::setVerticalTabsWidth(int width) { update([&](auto& v) { v.verticalTabsWidth = width; }); }
void AppSettingsWrap::setSearchEngine(int index) { update([&](auto& v) { v.searchEngine = index; }); }
void AppSettingsWrap::setRestoreSession(bool on) { update([&](auto& v) { v.restoreSession = on; }); }
void AppSettingsWrap::setNewTabStats(bool on) { update([&](auto& v) { v.newTabStats = on; }); }
void AppSettingsWrap::setLiteLevel(int level) { update([&](auto& v) { AppSettings::setLiteLevel(v, level); }); }
void AppSettingsWrap::toggleLite() { update([](auto& v) { AppSettings::toggleLite(v); }); }
void AppSettingsWrap::setLiteBlockImages(bool on) { update([&](auto& v) { v.liteBlockImages = on; }); }
void AppSettingsWrap::setLiteBlockStyles(bool on) { update([&](auto& v) { v.liteBlockStyles = on; }); }
void AppSettingsWrap::setLiteBlockFonts(bool on) { update([&](auto& v) { v.liteBlockFonts = on; }); }
void AppSettingsWrap::setLiteBlockMedia(bool on) { update([&](auto& v) { v.liteBlockMedia = on; }); }
void AppSettingsWrap::setLiteMediumImages(bool on) { update([&](auto& v) { v.liteMediumImages = on; }); }
void AppSettingsWrap::setLiteMediumFonts(bool on) { update([&](auto& v) { v.liteMediumFonts = on; }); }
void AppSettingsWrap::setLiteMediumMedia(bool on) { update([&](auto& v) { v.liteMediumMedia = on; }); }
void AppSettingsWrap::setShieldsEnabled(bool on) { update([&](auto& v) { v.shieldsEnabled = on; }); }
void AppSettingsWrap::setMpvProgram(const QString& program) { update([&](auto& v) { v.mpvProgram = program.trimmed().toStdString(); }); }
void AppSettingsWrap::setMpvArgs(const QString& args) { update([&](auto& v) { v.mpvArgs = args.trimmed().toStdString(); }); }

void AppSettingsWrap::setShieldsDisabledHosts(std::vector<std::string> hosts)
{
    update([&](auto& v) { v.shieldsDisabledHosts = std::move(hosts); });
}

void AppSettingsWrap::setFilterLists(std::vector<std::string> ids)
{
    update([&](auto& v) { v.filterLists = std::move(ids); });
}

void AppSettingsWrap::setFiltersUpdatedAt(long long seconds)
{
    update([&](auto& v) { v.filtersUpdatedAt = seconds; });
}

void AppSettingsWrap::setScriptletsVersion(const std::string& version)
{
    update([&](auto& v) { v.scriptletsVersion = version; });
}

void AppSettingsWrap::setScriptletsCheckedAt(long long seconds)
{
    update([&](auto& v) { v.scriptletsCheckedAt = seconds; });
}

void AppSettingsWrap::addBlocked(int count)
{
    if (count <= 0) return;
    update([&](auto& v) { v.blockedTotal += count; });
}

// ---------------------------------------------------------------- app lock

void AppSettingsWrap::setLockBusy(bool busy)
{
    if (busy == m_lockBusy) return;
    m_lockBusy = busy;
    emit appLockBusyChanged();
}

void AppSettingsWrap::setAppLock(const QString& current, const QString& password, const QString& repeat)
{
    if (m_lockBusy) return;
    if (password.isEmpty()) return emit appLockDone(false, tr("Enter a password."));
    if (password != repeat) return emit appLockDone(false, tr("The two passwords are not the same."));
    const applock::Record record = values().appLock;
    const bool wasOn = applock::isSet(record);
    setLockBusy(true);
    std::thread([this, record, wasOn, current = current.toStdString(), password = password.toStdString()] {
        const bool allowed = !wasOn || applock::verify(current, record);
        const applock::Record made = allowed ? applock::make(password) : applock::Record{};
        QMetaObject::invokeMethod(this, [this, allowed, made, wasOn] {
            setLockBusy(false);
            if (!allowed) return emit appLockDone(false, tr("The current password is wrong."));
            update([&](auto& v) { v.appLock = made; });
            save();
            emit appLockDone(true, wasOn ? tr("Password changed.") : tr("App lock is on. The password is asked at every start."));
        }, Qt::QueuedConnection);
    }).detach();
}

void AppSettingsWrap::removeAppLock(const QString& current)
{
    if (m_lockBusy || !appLockOn()) return;
    const applock::Record record = values().appLock;
    setLockBusy(true);
    std::thread([this, record, current = current.toStdString()] {
        const bool allowed = applock::verify(current, record);
        QMetaObject::invokeMethod(this, [this, allowed] {
            setLockBusy(false);
            if (!allowed) return emit appLockDone(false, tr("The current password is wrong."));
            update([](auto& v) { v.appLock = {}; });
            save();
            emit appLockDone(true, tr("App lock is off."));
        }, Qt::QueuedConnection);
    }).detach();
}

void AppSettingsWrap::resetToDefaults()
{
    const std::vector<std::string> lists = values().filterLists;
    const long long listsUpdatedAt = values().filtersUpdatedAt;
    update([&](auto& v) {
        v = AppSettings::Values{};
        v.filterLists = lists;
        v.filtersUpdatedAt = listsUpdatedAt;
    });
    save();
}

int AppSettingsWrap::historyAge() const
{
    const auto& ages = AppSettings::kHistoryAges;
    const auto it = std::find(std::begin(ages), std::end(ages), values().historyMaxAgeDays);
    return it == std::end(ages) ? 0 : int(it - std::begin(ages));
}

void AppSettingsWrap::setHistoryAge(int index)
{
    const auto& ages = AppSettings::kHistoryAges;
    if (index < 0 || index >= int(std::size(ages))) return;
    update([&](auto& v) { v.historyMaxAgeDays = ages[index]; });
}

void AppSettingsWrap::setOfferPasswords(bool on)
{
    update([&](auto& v) { v.offerPasswords = on; });
}

void AppSettingsWrap::setShowBookmarksBar(bool on)
{
    update([&](auto& v) { v.showBookmarksBar = on; });
}

void AppSettingsWrap::setBookmarksPlace(int place)
{
    update([&](auto& v) { v.bookmarksPlace = place; });
}

// ---------------------------------------------------------------- websites' colours

namespace {

// The scheme the web engine was given at start (it cannot change while it runs).
std::string& startScheme()
{
    static std::string scheme;
    return scheme;
}

} // namespace

void AppSettingsWrap::setWebsiteTheme(int theme)
{
    update([&](auto& v) { v.websiteTheme = theme; });
}

bool AppSettingsWrap::websiteThemeNeedsRestart() const
{
    return AppSettings::websiteScheme(values(), m_dark) != startScheme();
}

void AppSettingsWrap::applyWebsiteSchemeAtStart()
{
    // Read before the app object exists, so straight from the file; the desktop says nothing yet,
    // which counts as dark, as it does for LiteWeb's own theme.
    AppSettings settings;
    settings.load((QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation) + "/settings.json").toStdString());
    startScheme() = AppSettings::websiteScheme(settings.values, true);
    if (startScheme().empty()) return;
    // Chromium's own setting for prefers-color-scheme: 0 dark, 1 light.
    QByteArray flags = qgetenv("QTWEBENGINE_CHROMIUM_FLAGS");
    if (!flags.isEmpty()) flags += ' ';
    flags += startScheme() == "dark" ? "--blink-settings=preferredColorScheme=0" : "--blink-settings=preferredColorScheme=1";
    qputenv("QTWEBENGINE_CHROMIUM_FLAGS", flags);
}
