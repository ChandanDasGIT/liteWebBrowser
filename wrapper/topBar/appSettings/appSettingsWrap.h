#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QtQml/qqmlregistration.h>
#include "topBar/appSettings/appsettings.h"

class QQmlEngine;
class QJSEngine;

// All settings, for QML (AppSettingsWrap.verticalTabs, ...) and for the other wrappers
// (AppSettingsWrap::instance()). Every change is saved to settings.json shortly after.
class AppSettingsWrap : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // appearance
    Q_PROPERTY(int themeMode READ themeMode WRITE setThemeMode NOTIFY changed)
    Q_PROPERTY(bool darkTheme READ darkTheme NOTIFY darkThemeChanged)
    Q_PROPERTY(bool verticalTabs READ verticalTabs WRITE setVerticalTabs NOTIFY changed)
    Q_PROPERTY(bool verticalTabsCollapsed READ verticalTabsCollapsed WRITE setVerticalTabsCollapsed NOTIFY changed)
    Q_PROPERTY(bool verticalTabsHoverExpand READ verticalTabsHoverExpand WRITE setVerticalTabsHoverExpand NOTIFY changed)
    Q_PROPERTY(int verticalTabsWidth READ verticalTabsWidth WRITE setVerticalTabsWidth NOTIFY changed)
    Q_PROPERTY(int minVerticalTabsWidth READ minVerticalTabsWidth CONSTANT)
    Q_PROPERTY(int maxVerticalTabsWidth READ maxVerticalTabsWidth CONSTANT)
    // search and startup
    Q_PROPERTY(int searchEngine READ searchEngine WRITE setSearchEngine NOTIFY changed)
    Q_PROPERTY(QStringList searchEngineNames READ searchEngineNames CONSTANT)
    Q_PROPERTY(bool restoreSession READ restoreSession WRITE setRestoreSession NOTIFY changed)
    Q_PROPERTY(bool newTabStats READ newTabStats WRITE setNewTabStats NOTIFY changed)
    // lite mode
    Q_PROPERTY(int liteLevel READ liteLevel WRITE setLiteLevel NOTIFY changed)   // 0 off, 1 medium, 2 text
    Q_PROPERTY(bool liteMode READ liteMode NOTIFY changed)                        // any level on
    Q_PROPERTY(QStringList liteLevelNames READ liteLevelNames CONSTANT)
    Q_PROPERTY(bool liteBlockImages READ liteBlockImages WRITE setLiteBlockImages NOTIFY changed)
    Q_PROPERTY(bool liteBlockStyles READ liteBlockStyles WRITE setLiteBlockStyles NOTIFY changed)
    Q_PROPERTY(bool liteBlockFonts READ liteBlockFonts WRITE setLiteBlockFonts NOTIFY changed)
    Q_PROPERTY(bool liteBlockMedia READ liteBlockMedia WRITE setLiteBlockMedia NOTIFY changed)
    Q_PROPERTY(bool liteMediumImages READ liteMediumImages WRITE setLiteMediumImages NOTIFY changed)
    Q_PROPERTY(bool liteMediumFonts READ liteMediumFonts WRITE setLiteMediumFonts NOTIFY changed)
    Q_PROPERTY(bool liteMediumMedia READ liteMediumMedia WRITE setLiteMediumMedia NOTIFY changed)
    // shields
    Q_PROPERTY(bool shieldsEnabled READ shieldsEnabled WRITE setShieldsEnabled NOTIFY changed)
    Q_PROPERTY(qint64 blockedTotal READ blockedTotal NOTIFY blockedTotalChanged)
    // mpv
    Q_PROPERTY(QString mpvProgram READ mpvProgram WRITE setMpvProgram NOTIFY changed)
    Q_PROPERTY(QString mpvArgs READ mpvArgs WRITE setMpvArgs NOTIFY changed)

    Q_PROPERTY(bool appLockOn READ appLockOn NOTIFY changed)
    Q_PROPERTY(bool appLockBusy READ appLockBusy NOTIFY appLockBusyChanged)

    // Index into AppSettings::kHistoryAges (Forever, 1 year, 90, 30, 7 days).
    Q_PROPERTY(int historyAge READ historyAge WRITE setHistoryAge NOTIFY changed)
    Q_PROPERTY(bool offerPasswords READ offerPasswords WRITE setOfferPasswords NOTIFY changed)
    Q_PROPERTY(bool showBookmarksBar READ showBookmarksBar WRITE setShowBookmarksBar NOTIFY changed)
    // 0 the bar under the toolbar, 1 a panel in the vertical sidebar (the choice, kept as made).
    Q_PROPERTY(int bookmarksPlace READ bookmarksPlace WRITE setBookmarksPlace NOTIFY changed)
    // Where bookmarks show now: the sidebar panel only while vertical tabs are on.
    Q_PROPERTY(bool bookmarksInSidebar READ bookmarksInSidebar NOTIFY changed)
    // Websites' colours: 0 follow LiteWeb's theme, 1 always dark (forced), 2 as each site decides.
    Q_PROPERTY(int websiteTheme READ websiteTheme WRITE setWebsiteTheme NOTIFY changed)
    // What sites are told now differs from what they were told at start: a restart applies it.
    Q_PROPERTY(bool websiteThemeNeedsRestart READ websiteThemeNeedsRestart NOTIFY changed)

public:
    static AppSettingsWrap* instance();
    static AppSettingsWrap* create(QQmlEngine*, QJSEngine*);

    const AppSettings::Values& values() const noexcept { return m_settings.values; }

    int themeMode() const { return values().themeMode; }
    bool darkTheme() const { return m_dark; }
    bool verticalTabs() const { return values().verticalTabs; }
    bool verticalTabsCollapsed() const { return values().verticalTabsCollapsed; }
    bool verticalTabsHoverExpand() const { return values().verticalTabsHoverExpand; }
    int verticalTabsWidth() const { return values().verticalTabsWidth; }
    int minVerticalTabsWidth() const { return AppSettings::kMinVerticalTabsWidth; }
    int maxVerticalTabsWidth() const { return AppSettings::kMaxVerticalTabsWidth; }
    int searchEngine() const { return values().searchEngine; }
    QStringList searchEngineNames() const;
    bool restoreSession() const { return values().restoreSession; }
    bool newTabStats() const { return values().newTabStats; }
    int liteLevel() const { return values().liteLevel; }
    bool liteMode() const { return values().liteLevel > 0; }
    QStringList liteLevelNames() const;
    bool liteBlockImages() const { return values().liteBlockImages; }
    bool liteBlockStyles() const { return values().liteBlockStyles; }
    bool liteBlockFonts() const { return values().liteBlockFonts; }
    bool liteBlockMedia() const { return values().liteBlockMedia; }
    bool liteMediumImages() const { return values().liteMediumImages; }
    bool liteMediumFonts() const { return values().liteMediumFonts; }
    bool liteMediumMedia() const { return values().liteMediumMedia; }
    LiteModeToggle::Options liteOptions() const { return AppSettings::liteOptions(values()); }
    bool shieldsEnabled() const { return values().shieldsEnabled; }
    qint64 blockedTotal() const { return values().blockedTotal; }
    QString mpvProgram() const { return QString::fromStdString(values().mpvProgram); }
    QString mpvArgs() const { return QString::fromStdString(values().mpvArgs); }
    bool appLockOn() const { return applock::isSet(values().appLock); }
    bool appLockBusy() const { return m_lockBusy; }
    const applock::Record& appLockRecord() const { return values().appLock; }
    int historyAge() const;
    void setHistoryAge(int index);
    int historyMaxAgeDays() const { return values().historyMaxAgeDays; }
    bool offerPasswords() const { return values().offerPasswords; }
    void setOfferPasswords(bool on);
    bool showBookmarksBar() const { return values().showBookmarksBar; }
    void setShowBookmarksBar(bool on);
    int bookmarksPlace() const { return values().bookmarksPlace; }
    void setBookmarksPlace(int place);
    bool bookmarksInSidebar() const { return values().bookmarksPlace == 1 && values().verticalTabs; }
    int websiteTheme() const { return values().websiteTheme; }
    void setWebsiteTheme(int theme);
    bool websiteThemeNeedsRestart() const;
    // Before the web engine starts: tells it the scheme websites should get (main.cpp).
    static void applyWebsiteSchemeAtStart();

    void setThemeMode(int mode);
    void setVerticalTabs(bool on);
    void setVerticalTabsCollapsed(bool on);
    void setVerticalTabsHoverExpand(bool on);
    void setVerticalTabsWidth(int width);
    void setSearchEngine(int index);
    void setRestoreSession(bool on);
    void setNewTabStats(bool on);
    void setLiteLevel(int level);
    Q_INVOKABLE void toggleLite();
    // App lock. Sets or changes the password (the current one must match while a lock is set), or
    // removes the lock. The hashing runs off the UI thread; the outcome comes as appLockDone.
    Q_INVOKABLE void setAppLock(const QString& current, const QString& password, const QString& repeat);
    Q_INVOKABLE void removeAppLock(const QString& current);

    // The settings tab's pages and their addresses ("browser://settings/shields").
    Q_INVOKABLE QUrl pageUrl(int page) const;
    Q_INVOKABLE int pageOfUrl(const QUrl& url) const;
    void setLiteBlockImages(bool on);
    void setLiteBlockStyles(bool on);
    void setLiteBlockFonts(bool on);
    void setLiteBlockMedia(bool on);
    void setLiteMediumImages(bool on);
    void setLiteMediumFonts(bool on);
    void setLiteMediumMedia(bool on);
    void setShieldsEnabled(bool on);
    void setMpvProgram(const QString& program);
    void setMpvArgs(const QString& args);

    // For the other wrappers (not shown in Settings as plain fields).
    void setShieldsDisabledHosts(std::vector<std::string> hosts);
    void setFilterLists(std::vector<std::string> ids);
    void setFiltersUpdatedAt(long long seconds);
    void setScriptletsVersion(const std::string& version);
    void setScriptletsCheckedAt(long long seconds);
    void addBlocked(int count);

    // After "Forgot password" deleted settings.json: every setting back to its default, except the
    // ad blocker's lists, which the reset keeps. Saved at once.
    void resetToDefaults();

    // Folders for the other wrappers: the data folder holds the session and the filter lists.
    static QString dataFolder();

signals:
    void changed();
    void darkThemeChanged();
    void blockedTotalChanged();
    void liteChanged();         // lite mode or what it blocks
    void shieldsChanged();      // shields on/off or the per-site list
    void filterListsChanged();
    void appLockBusyChanged();
    void appLockDone(bool ok, const QString& message);

private:
    explicit AppSettingsWrap(QObject* parent = nullptr);

    // Applies a change made to a copy of the values; emits and saves if anything differs.
    template <typename Change>
    void update(Change change);
    void updateDark();
    void scheduleSave();
    void save();

    AppSettings m_settings;
    QString m_path;
    QTimer m_saveTimer;
    bool m_dark = true;
    bool m_lockBusy = false;
    void setLockBusy(bool busy);
};
