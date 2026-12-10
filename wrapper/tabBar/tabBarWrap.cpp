#include "tabBarWrap.h"

#include "appSettingsWrap.h"
#include "common/profile/browserprofile.h"
#include "common/session/sessionstore.h"
#include "qtConvert.h"

#include <QCoreApplication>
#include <QWebEngineNewWindowRequest>

TabBarWrap::TabBarWrap(QObject* parent)
    : QAbstractListModel(parent)
    , m_sessionPath(qtconvert::toQString(BrowserProfile::sessionPath(qtconvert::toStd(AppSettingsWrap::dataFolder()), false)))
{
    m_saveTimer.setSingleShot(true);
    m_saveTimer.setInterval(1500);
    connect(&m_saveTimer, &QTimer::timeout, this, &TabBarWrap::saveSession);
    connect(this, &TabBarWrap::activeChanged, this, &TabBarWrap::activeInternalUrlChanged);
    connect(this, &TabBarWrap::activeTitleChanged, this, &TabBarWrap::windowTitleChanged);
    connect(this, &TabBarWrap::privateWindowChanged, this, &TabBarWrap::windowTitleChanged);
    connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, this, &TabBarWrap::saveSession);
}

TabBarWrap::~TabBarWrap()
{
    if (m_saveTimer.isActive()) saveSession();
}

int TabBarWrap::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : m_tabBar.count();
}

QVariant TabBarWrap::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_tabBar.count()) return {};
    const TabBar::Tab& tab = m_tabBar.at(index.row());
    switch (role) {
    case TabIdRole: return tab.id;
    case TabUrlRole: return qtconvert::toQUrl(tab.url);
    case TabTitleRole: return qtconvert::toQString(TabBar::displayTitle(tab));
    case TabIconRole: return qtconvert::toQUrl(tab.iconUrl);
    case TabLoadingRole: return tab.loading;
    case TabActiveRole: return index.row() == m_tabBar.activeIndex();
    case TabPinnedRole: return tab.pinned;
    case TabAudibleRole: return tab.audible;
    case TabMutedRole: return tab.muted;
    case TabDeferredRole: return tab.deferred;
    case TabNewTabPageRole: return TabBar::isNewTabPage(tab.url);
    case TabSettingsPageRole: return TabBar::isSettingsPage(tab.url);
    case TabBookmarksPageRole: return TabBar::isBookmarksPage(tab.url);
    case TabHistoryPageRole: return TabBar::isHistoryPage(tab.url);
    case TabPasswordsPageRole: return TabBar::isPasswordsPage(tab.url);
    case TabScriptsPageRole: return TabBar::isScriptsPage(tab.url);
    default: return {};
    }
}

QHash<int, QByteArray> TabBarWrap::roleNames() const
{
    return {
        {TabIdRole, "tabId"},
        {TabUrlRole, "tabUrl"},
        {TabTitleRole, "tabTitle"},
        {TabIconRole, "tabIcon"},
        {TabLoadingRole, "tabLoading"},
        {TabActiveRole, "tabActive"},
        {TabPinnedRole, "tabPinned"},
        {TabAudibleRole, "tabAudible"},
        {TabMutedRole, "tabMuted"},
        {TabDeferredRole, "tabDeferred"},
        {TabNewTabPageRole, "tabNewTabPage"},
        {TabSettingsPageRole, "tabSettingsPage"},
        {TabBookmarksPageRole, "tabBookmarksPage"},
        {TabHistoryPageRole, "tabHistoryPage"},
        {TabPasswordsPageRole, "tabPasswordsPage"},
        {TabScriptsPageRole, "tabScriptsPage"},
    };
}

QString TabBarWrap::activeTitle() const
{
    const int index = m_tabBar.activeIndex();
    return index < 0 ? QString() : qtconvert::toQString(TabBar::displayTitle(m_tabBar.at(index)));
}

QString TabBarWrap::activeInternalUrl() const
{
    const int index = m_tabBar.activeIndex();
    if (index < 0 || !TabBar::isInternalPage(m_tabBar.at(index).url)) return {};
    return qtconvert::toQString(m_tabBar.at(index).url);
}

// ---------------------------------------------------------------- session

void TabBarWrap::setPrivateWindow(bool on)
{
    m_privateWindow = on;
    m_sessionPath = qtconvert::toQString(BrowserProfile::sessionPath(qtconvert::toStd(AppSettingsWrap::dataFolder()), on));
    emit privateWindowChanged();
}

QString TabBarWrap::windowTitle() const
{
    return qtconvert::toQString(BrowserProfile::windowTitle(qtconvert::toStd(activeTitle()), m_privateWindow));
}

void TabBarWrap::startSession()
{
    if (m_started) return;
    m_started = true;

    if (AppSettingsWrap::instance()->restoreSession()) {
        if (const auto session = SessionStore::load(m_sessionPath.toStdString())) {
            beginResetModel();
            m_tabBar.restore(*session);
            endResetModel();
            emit countChanged();
            emit activeChanged();
            emit activeTitleChanged();
            return;
        }
    }
    newTab();
}

void TabBarWrap::scheduleSave()
{
    if (m_started) m_saveTimer.start();
}

void TabBarWrap::saveSession()
{
    m_saveTimer.stop();
    if (!m_started || m_tabBar.count() == 0) return;   // between the last tab closing and its new tab
    SessionStore::save(m_sessionPath.toStdString(), m_tabBar.session());
}

// ---------------------------------------------------------------- opening

template <typename Operation>
void TabBarWrap::insertWith(Operation operation)
{
    const int previousActive = m_tabBar.activeIndex();
    TabBar next = m_tabBar;
    const int index = operation(next);
    if (index < 0) return;

    beginInsertRows({}, index, index);
    m_tabBar = std::move(next);
    endInsertRows();
    emit countChanged();

    // The old active row moved one place right if the new tab went in front of it.
    const int shiftedPrevious = previousActive >= index ? previousActive + 1 : previousActive;
    activeMoved(shiftedPrevious);
    scheduleSave();
}

void TabBarWrap::newTab(const QUrl& url)
{
    const std::string target = url.isEmpty() ? std::string(TabBar::kNewTabUrl) : qtconvert::toStd(url);
    insertWith([&](TabBar& tabs) { return tabs.openAtEnd(target, true); });
}

void TabBarWrap::openFromPage(const QUrl& url, int destination)
{
    const bool background = destination == QWebEngineNewWindowRequest::InNewBackgroundTab;
    insertWith([&](TabBar& tabs) { return tabs.openFromActive(qtconvert::toStd(url), !background); });
}

void TabBarWrap::openInBackground(const QUrl& url)
{
    insertWith([&](TabBar& tabs) { return tabs.openFromActive(qtconvert::toStd(url), false); });
}

void TabBarWrap::duplicateTab(int tabId)
{
    insertWith([&](TabBar& tabs) { return tabs.duplicate(tabId); });
}

void TabBarWrap::reopenClosedTab()
{
    insertWith([](TabBar& tabs) { return tabs.reopenClosed(); });
}

void TabBarWrap::showPage(std::string_view base, const std::string& url)
{
    const int index = m_tabBar.firstIndexOfPage(base);
    if (index < 0) {
        insertWith([&](TabBar& tabs) { return tabs.openAtEnd(url, true); });
        return;
    }
    const int id = m_tabBar.at(index).id;
    setTabUrl(id, qtconvert::toQUrl(url));
    activateTab(id);
}

void TabBarWrap::openSettings(int page)
{
    showPage(TabBar::kSettingsUrl, AppSettings::pageUrl(page));
}

void TabBarWrap::openBookmarks()
{
    showPage(TabBar::kBookmarksUrl, std::string(TabBar::kBookmarksUrl));
}

void TabBarWrap::openHistory()
{
    showPage(TabBar::kHistoryUrl, std::string(TabBar::kHistoryUrl));
}

void TabBarWrap::openPasswords()
{
    showPage(TabBar::kPasswordsUrl, std::string(TabBar::kPasswordsUrl));
}

void TabBarWrap::openScripts()
{
    showPage(TabBar::kScriptsUrl, std::string(TabBar::kScriptsUrl));
}

bool TabBarWrap::openInternal(const QUrl& url)
{
    const std::string text = qtconvert::toStd(url);
    if (TabBar::isSettingsPage(text)) openSettings(AppSettings::pageOfUrl(text));
    else if (TabBar::isBookmarksPage(text)) openBookmarks();
    else if (TabBar::isHistoryPage(text)) openHistory();
    else if (TabBar::isPasswordsPage(text)) openPasswords();
    else if (TabBar::isScriptsPage(text)) openScripts();
    else return false;
    return true;
}

// ---------------------------------------------------------------- closing

void TabBarWrap::closeTab(int tabId)
{
    const int index = m_tabBar.indexOf(tabId);
    if (index < 0) return;
    const int previousActive = m_tabBar.activeIndex();
    const bool wasActive = index == previousActive;

    beginRemoveRows({}, index, index);
    m_tabBar.close(tabId);
    endRemoveRows();
    emit countChanged();

    if (m_tabBar.count() == 0) {
        emit activeChanged();
        emit activeTitleChanged();
        emit lastTabClosed();
        return;
    }
    // The old active row is gone, so only the new one needs its roles refreshed.
    if (wasActive) changed(m_tabBar.activeIndex(), {TabActiveRole, TabDeferredRole});
    if (wasActive || m_tabBar.activeIndex() != previousActive) {
        emit activeChanged();
        emit activeTitleChanged();
    }
    scheduleSave();
}

void TabBarWrap::closeActiveTab()
{
    closeTab(m_tabBar.activeId());
}

void TabBarWrap::closeOtherTabs(int tabId)
{
    activateTab(tabId);
    for (int id : m_tabBar.otherUnpinnedIds(tabId)) closeTab(id);
}

void TabBarWrap::closeTabsToRight(int tabId)
{
    for (int id : m_tabBar.idsRightOf(tabId)) closeTab(id);
}

// ---------------------------------------------------------------- switching and moving

void TabBarWrap::activateTab(int tabId)
{
    const int previousActive = m_tabBar.activeIndex();
    if (m_tabBar.activate(tabId)) activeMoved(previousActive);
}

void TabBarWrap::activateIndex(int index)
{
    const int previousActive = m_tabBar.activeIndex();
    if (m_tabBar.activateIndex(index)) activeMoved(previousActive);
}

void TabBarWrap::activateLast()
{
    activateIndex(m_tabBar.count() - 1);
}

void TabBarWrap::activateNext()
{
    const int previousActive = m_tabBar.activeIndex();
    m_tabBar.activateNext();
    activeMoved(previousActive);
}

void TabBarWrap::activatePrevious()
{
    const int previousActive = m_tabBar.activeIndex();
    m_tabBar.activatePrevious();
    activeMoved(previousActive);
}

void TabBarWrap::moveTab(int from, int to)
{
    if (!m_tabBar.canMove(from, to)) return;
    // Qt counts the destination before the move: moving down needs one past the target.
    if (!beginMoveRows({}, from, from, {}, to > from ? to + 1 : to)) return;
    m_tabBar.move(from, to);
    endMoveRows();
    emit activeChanged();
    scheduleSave();
}

void TabBarWrap::setTabPinned(int tabId, bool pinned)
{
    const int from = m_tabBar.indexOf(tabId);
    const int to = m_tabBar.pinTarget(tabId, pinned);
    if (from < 0 || to < 0) return;

    const bool moves = from != to;
    if (moves && !beginMoveRows({}, from, from, {}, to > from ? to + 1 : to)) return;
    m_tabBar.setPinned(tabId, pinned);
    if (moves) endMoveRows();
    changed(to, {TabPinnedRole});
    emit countChanged();                // pinnedCount
    emit activeChanged();
    scheduleSave();
}

void TabBarWrap::toggleTabMuted(int tabId)
{
    const int index = m_tabBar.indexOf(tabId);
    if (index < 0) return;
    changed(m_tabBar.setMuted(tabId, !m_tabBar.at(index).muted), {TabMutedRole});
}

void TabBarWrap::activeMoved(int previousActive)
{
    const int now = m_tabBar.activeIndex();
    if (now == previousActive) return;
    if (previousActive >= 0 && previousActive < count()) changed(previousActive, {TabActiveRole});
    if (now >= 0) changed(now, {TabActiveRole, TabDeferredRole});
    emit activeChanged();
    emit activeTitleChanged();
    scheduleSave();
}

// ---------------------------------------------------------------- reports from the web views

void TabBarWrap::setTabUrl(int tabId, const QUrl& url)
{
    // The title falls back to the host, so it may change with the url.
    const int index = m_tabBar.setUrl(tabId, qtconvert::toStd(url));
    changed(index, {TabUrlRole, TabTitleRole, TabNewTabPageRole, TabSettingsPageRole, TabBookmarksPageRole, TabHistoryPageRole, TabPasswordsPageRole, TabScriptsPageRole});
    if (index >= 0) scheduleSave();
    if (index >= 0 && index == m_tabBar.activeIndex()) emit activeInternalUrlChanged();
}

void TabBarWrap::setTabTitle(int tabId, const QString& title)
{
    const int index = m_tabBar.setTitle(tabId, qtconvert::toStd(title));
    changed(index, {TabTitleRole});
    if (index >= 0) scheduleSave();
}

void TabBarWrap::setTabIcon(int tabId, const QUrl& icon)
{
    changed(m_tabBar.setIconUrl(tabId, icon.toString().toStdString()), {TabIconRole});
}

void TabBarWrap::setTabLoading(int tabId, bool loading)
{
    changed(m_tabBar.setLoading(tabId, loading), {TabLoadingRole});
}

void TabBarWrap::setTabAudible(int tabId, bool audible)
{
    changed(m_tabBar.setAudible(tabId, audible), {TabAudibleRole});
}

void TabBarWrap::changed(int index, QList<int> roles)
{
    if (index < 0) return;
    const QModelIndex row = this->index(index);
    emit dataChanged(row, row, roles);
    if (index == m_tabBar.activeIndex() && roles.contains(TabTitleRole)) emit activeTitleChanged();
}
