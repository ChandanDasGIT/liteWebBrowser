#pragma once

#include <QAbstractListModel>
#include <QString>
#include <QTimer>
#include <QUrl>
#include <QtQml/qqmlregistration.h>
#include "tabBar/tabbar.h"

// The window's tabs as a QML list model. The horizontal strip, the vertical sidebar and the web
// views all use it:
//     Repeater { model: tabs; delegate: BrowserView { required property int tabId ... } }
// Role names start with "tab" so they never clash with WebEngineView's own url/title/loading.
// The tabs are saved to session.json as they change and brought back at the next start.
class TabBarWrap : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int pinnedCount READ pinnedCount NOTIFY countChanged)
    Q_PROPERTY(int activeIndex READ activeIndex NOTIFY activeChanged)
    Q_PROPERTY(int activeTabId READ activeTabId NOTIFY activeChanged)
    Q_PROPERTY(QString activeTitle READ activeTitle NOTIFY activeTitleChanged)
    Q_PROPERTY(bool canReopen READ canReopen NOTIFY countChanged)
    // The address of the active tab while it shows a page of the browser's own (settings,
    // bookmarks), else empty.
    Q_PROPERTY(QString activeInternalUrl READ activeInternalUrl NOTIFY activeInternalUrlChanged)
    // A private window's tabs are not saved and its pages leave no history.
    Q_PROPERTY(bool privateWindow READ privateWindow WRITE setPrivateWindow NOTIFY privateWindowChanged)
    Q_PROPERTY(QString windowTitle READ windowTitle NOTIFY windowTitleChanged)

public:
    enum Role {
        TabIdRole = Qt::UserRole + 1,
        TabUrlRole,
        TabTitleRole,
        TabIconRole,
        TabLoadingRole,
        TabActiveRole,
        TabPinnedRole,
        TabAudibleRole,
        TabMutedRole,
        TabDeferredRole,
        TabNewTabPageRole,
        TabSettingsPageRole,
        TabBookmarksPageRole,
        TabHistoryPageRole,
        TabPasswordsPageRole,
        TabScriptsPageRole,
    };
    Q_ENUM(Role)

    explicit TabBarWrap(QObject* parent = nullptr);
    ~TabBarWrap() override;

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const noexcept { return m_tabBar.count(); }
    int pinnedCount() const noexcept { return m_tabBar.pinnedCount(); }
    int activeIndex() const noexcept { return m_tabBar.activeIndex(); }
    int activeTabId() const noexcept { return m_tabBar.activeId(); }
    QString activeTitle() const;
    bool canReopen() const noexcept { return m_tabBar.hasClosed(); }
    QString activeInternalUrl() const;
    bool privateWindow() const noexcept { return m_privateWindow; }
    void setPrivateWindow(bool on);
    QString windowTitle() const;

    // The first tabs of the window: the last session if Settings keep it, else a new tab page.
    Q_INVOKABLE void startSession();

    // ---- opening ----
    // "+" button / Ctrl+T. An empty url opens the new tab page.
    Q_INVOKABLE void newTab(const QUrl& url = {});
    // A page asked for a new tab (target="_blank", middle click, window.open).
    // destination is WebEngineNewWindowRequest.destination: background tabs are not activated.
    Q_INVOKABLE void openFromPage(const QUrl& url, int destination);
    Q_INVOKABLE void openInBackground(const QUrl& url);
    Q_INVOKABLE void duplicateTab(int tabId);
    Q_INVOKABLE void reopenClosedTab();
    // Shows the settings at that page (AppSettings page order): in the settings tab if one is
    // open, else in a new tab.
    Q_INVOKABLE void openSettings(int page);
    // The bookmark manager, in its tab if one is open, else in a new tab.
    Q_INVOKABLE void openBookmarks();
    Q_INVOKABLE void openHistory();
    Q_INVOKABLE void openPasswords();
    Q_INVOKABLE void openScripts();
    // Opens a typed browser address (settings, bookmarks) in its tab. False for any other address.
    Q_INVOKABLE bool openInternal(const QUrl& url);

    // ---- closing ----
    Q_INVOKABLE void closeTab(int tabId);
    Q_INVOKABLE void closeActiveTab();
    Q_INVOKABLE void closeOtherTabs(int tabId);
    Q_INVOKABLE void closeTabsToRight(int tabId);

    // ---- switching and moving ----
    Q_INVOKABLE void activateTab(int tabId);
    Q_INVOKABLE void activateIndex(int index);      // Ctrl+1 … Ctrl+8
    Q_INVOKABLE void activateLast();                // Ctrl+9
    Q_INVOKABLE void activateNext();
    Q_INVOKABLE void activatePrevious();
    Q_INVOKABLE void moveTab(int from, int to);     // drag and drop; out-of-range targets are ignored
    Q_INVOKABLE void setTabPinned(int tabId, bool pinned);
    Q_INVOKABLE void toggleTabMuted(int tabId);
    Q_INVOKABLE void reloadTab(int tabId) { emit reloadRequested(tabId); }

    // ---- reports from a tab's web view ----
    Q_INVOKABLE void setTabUrl(int tabId, const QUrl& url);
    Q_INVOKABLE void setTabTitle(int tabId, const QString& title);
    Q_INVOKABLE void setTabIcon(int tabId, const QUrl& icon);
    Q_INVOKABLE void setTabLoading(int tabId, bool loading);
    Q_INVOKABLE void setTabAudible(int tabId, bool audible);

signals:
    void countChanged();
    void activeChanged();
    void activeTitleChanged();
    void activeInternalUrlChanged();
    void privateWindowChanged();
    void windowTitleChanged();
    void lastTabClosed();
    // The private window of these tabs is closing: its pop-ups close too.
    void windowGoing();
    void reloadRequested(int tabId);

private:
    // Runs an operation that adds one tab on a copy first to learn the new row, then announces it.
    template <typename Operation>
    void insertWith(Operation operation);
    void changed(int index, QList<int> roles);
    void activeMoved(int previousActive);
    void showPage(std::string_view base, const std::string& url);
    void scheduleSave();
    void saveSession();

    TabBar m_tabBar;
    QTimer m_saveTimer;
    QString m_sessionPath;
    bool m_started = false;
    bool m_privateWindow = false;
};
