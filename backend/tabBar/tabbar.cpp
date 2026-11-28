#include "tabbar.h"

#include "common/url/urlutils.h"

#include <algorithm>

namespace {
constexpr std::size_t kMaxClosed = 25;
}

// ---------------------------------------------------------------- opening

int TabBar::insert(int index, Tab tab, bool activate)
{
    // Unpinned tabs never go in front of pinned ones, and pinned ones never behind others.
    const int pinned = pinnedCount();
    index = tab.pinned ? std::clamp(index, 0, pinned) : std::clamp(index, pinned, count());

    tab.id = m_nextId++;
    m_tabs.insert(m_tabs.begin() + index, std::move(tab));

    if (m_activeIndex >= index) ++m_activeIndex;      // the active tab moved right
    if (activate || m_activeIndex < 0) setActive(index);
    return index;
}

void TabBar::setActive(int index)
{
    m_activeIndex = index;
    m_openedFromActive = 0;
    if (index >= 0) m_tabs[static_cast<std::size_t>(index)].deferred = false;
}

int TabBar::openAtEnd(std::string url, bool activate)
{
    Tab tab;
    tab.url = std::move(url);
    return insert(count(), std::move(tab), activate);
}

int TabBar::openFromActive(std::string url, bool activate)
{
    if (m_activeIndex < 0) return openAtEnd(std::move(url), activate);
    Tab tab;
    tab.url = std::move(url);
    const int index = std::max(m_activeIndex + 1 + m_openedFromActive, pinnedCount());
    const int inserted = insert(index, std::move(tab), false);
    ++m_openedFromActive;
    if (activate) setActive(inserted);
    return inserted;
}

int TabBar::duplicate(int id)
{
    const int index = indexOf(id);
    if (index < 0) return -1;
    Tab copy;
    copy.url = m_tabs[static_cast<std::size_t>(index)].url;
    copy.title = m_tabs[static_cast<std::size_t>(index)].title;
    copy.pinned = m_tabs[static_cast<std::size_t>(index)].pinned;
    return insert(index + 1, std::move(copy), true);
}

int TabBar::reopenClosed()
{
    if (m_closed.empty()) return -1;
    ClosedTab closed = std::move(m_closed.back());
    m_closed.pop_back();
    Tab tab;
    tab.url = std::move(closed.url);
    tab.title = std::move(closed.title);
    tab.pinned = closed.pinned;
    return insert(closed.index, std::move(tab), true);
}

// ---------------------------------------------------------------- closing

int TabBar::close(int id)
{
    const int index = indexOf(id);
    if (index < 0) return -1;

    const Tab& tab = m_tabs[static_cast<std::size_t>(index)];
    if (!isNewTabPage(tab.url)) {
        m_closed.push_back({tab.url, tab.title, index, tab.pinned});
        if (m_closed.size() > kMaxClosed) m_closed.erase(m_closed.begin());
    }
    m_tabs.erase(m_tabs.begin() + index);

    if (m_tabs.empty()) {
        m_activeIndex = -1;
    } else if (index < m_activeIndex) {
        --m_activeIndex;
    } else if (index == m_activeIndex) {
        setActive(std::min(index, count() - 1));        // the right neighbour slid into this place
    } else if (index <= m_activeIndex + m_openedFromActive) {
        --m_openedFromActive;                           // one of the opened links went away
    }
    return index;
}

std::vector<int> TabBar::otherUnpinnedIds(int id) const
{
    std::vector<int> ids;
    for (const auto& tab : m_tabs)
        if (tab.id != id && !tab.pinned) ids.push_back(tab.id);
    return ids;
}

std::vector<int> TabBar::idsRightOf(int id) const
{
    std::vector<int> ids;
    const int index = indexOf(id);
    if (index < 0) return ids;
    for (int i = index + 1; i < count(); ++i)
        if (!m_tabs[static_cast<std::size_t>(i)].pinned) ids.push_back(m_tabs[static_cast<std::size_t>(i)].id);
    return ids;
}

// ---------------------------------------------------------------- switching and moving

bool TabBar::activate(int id)
{
    return activateIndex(indexOf(id));
}

bool TabBar::activateIndex(int index)
{
    if (index < 0 || index >= count() || index == m_activeIndex) return false;
    setActive(index);
    return true;
}

void TabBar::activateNext()
{
    if (count() < 2) return;
    setActive((m_activeIndex + 1) % count());
}

void TabBar::activatePrevious()
{
    if (count() < 2) return;
    setActive((m_activeIndex - 1 + count()) % count());
}

bool TabBar::canMove(int from, int to) const
{
    if (from < 0 || from >= count() || to < 0 || to >= count() || from == to) return false;
    const bool pinned = m_tabs[static_cast<std::size_t>(from)].pinned;
    const int pinnedTabs = pinnedCount();
    return pinned ? to < pinnedTabs : to >= pinnedTabs;
}

bool TabBar::move(int from, int to)
{
    if (!canMove(from, to)) return false;
    const int activeId = this->activeId();
    if (from < to)
        std::rotate(m_tabs.begin() + from, m_tabs.begin() + from + 1, m_tabs.begin() + to + 1);
    else
        std::rotate(m_tabs.begin() + to, m_tabs.begin() + from, m_tabs.begin() + from + 1);
    m_activeIndex = indexOf(activeId);
    m_openedFromActive = 0;
    return true;
}

int TabBar::pinTarget(int id, bool pinned) const
{
    const int index = indexOf(id);
    if (index < 0 || m_tabs[static_cast<std::size_t>(index)].pinned == pinned) return -1;
    // Pinning puts it at the end of the pinned group; unpinning at the start of the others.
    const int pinnedTabs = pinnedCount();
    return pinned ? pinnedTabs : pinnedTabs - 1;
}

bool TabBar::setPinned(int id, bool pinned)
{
    const int target = pinTarget(id, pinned);
    if (target < 0) return false;
    const int from = indexOf(id);
    const int activeId = this->activeId();
    Tab tab = std::move(m_tabs[static_cast<std::size_t>(from)]);
    tab.pinned = pinned;
    m_tabs.erase(m_tabs.begin() + from);
    m_tabs.insert(m_tabs.begin() + target, std::move(tab));
    m_activeIndex = indexOf(activeId);
    m_openedFromActive = 0;
    return true;
}

// ---------------------------------------------------------------- reports from the page

int TabBar::setUrl(int id, std::string url)
{
    const int index = indexOf(id);
    if (index < 0 || m_tabs[static_cast<std::size_t>(index)].url == url) return -1;
    m_tabs[static_cast<std::size_t>(index)].url = std::move(url);
    return index;
}

int TabBar::setTitle(int id, std::string title)
{
    const int index = indexOf(id);
    if (index < 0 || m_tabs[static_cast<std::size_t>(index)].title == title) return -1;
    m_tabs[static_cast<std::size_t>(index)].title = std::move(title);
    return index;
}

int TabBar::setIconUrl(int id, std::string iconUrl)
{
    const int index = indexOf(id);
    if (index < 0 || m_tabs[static_cast<std::size_t>(index)].iconUrl == iconUrl) return -1;
    m_tabs[static_cast<std::size_t>(index)].iconUrl = std::move(iconUrl);
    return index;
}

int TabBar::setLoading(int id, bool loading)
{
    const int index = indexOf(id);
    if (index < 0 || m_tabs[static_cast<std::size_t>(index)].loading == loading) return -1;
    m_tabs[static_cast<std::size_t>(index)].loading = loading;
    return index;
}

int TabBar::setAudible(int id, bool audible)
{
    const int index = indexOf(id);
    if (index < 0 || m_tabs[static_cast<std::size_t>(index)].audible == audible) return -1;
    m_tabs[static_cast<std::size_t>(index)].audible = audible;
    return index;
}

int TabBar::setMuted(int id, bool muted)
{
    const int index = indexOf(id);
    if (index < 0 || m_tabs[static_cast<std::size_t>(index)].muted == muted) return -1;
    m_tabs[static_cast<std::size_t>(index)].muted = muted;
    return index;
}

// ---------------------------------------------------------------- reading

int TabBar::pinnedCount() const noexcept
{
    int pinned = 0;
    while (pinned < count() && m_tabs[static_cast<std::size_t>(pinned)].pinned) ++pinned;
    return pinned;
}

int TabBar::indexOf(int id) const
{
    for (int i = 0; i < count(); ++i)
        if (m_tabs[static_cast<std::size_t>(i)].id == id) return i;
    return -1;
}

int TabBar::firstIndexOfPage(std::string_view base) const
{
    for (int i = 0; i < count(); ++i)
        if (isPageOf(m_tabs[static_cast<std::size_t>(i)].url, base)) return i;
    return -1;
}

bool TabBar::isPageOf(std::string_view url, std::string_view base)
{
    if (!url.starts_with(base)) return false;
    const std::string_view rest = url.substr(base.size());
    return rest.empty() || rest.front() == '/';
}

std::string TabBar::displayTitle(const Tab& tab)
{
    if (isSettingsPage(tab.url)) return "Settings";
    if (isBookmarksPage(tab.url)) return "Bookmarks";
    if (isHistoryPage(tab.url)) return "History";
    if (isPasswordsPage(tab.url)) return "Passwords";
    if (isScriptsPage(tab.url)) return "User scripts";
    if (!tab.title.empty() && tab.title != tab.url && !isNewTabPage(tab.title)) return tab.title;
    if (isNewTabPage(tab.url)) return "New Tab";
    const std::string host = urlutils::hostOf(tab.url);
    return host.empty() ? tab.url : host;
}

// ---------------------------------------------------------------- session

SessionStore::Session TabBar::session() const
{
    SessionStore::Session session;
    for (const auto& tab : m_tabs) session.tabs.push_back({tab.url, tab.title, tab.pinned});
    session.activeIndex = std::max(0, m_activeIndex);
    return session;
}

void TabBar::restore(const SessionStore::Session& session)
{
    m_tabs.clear();
    m_activeIndex = -1;
    m_openedFromActive = 0;
    for (const auto& saved : session.tabs) {
        Tab tab;
        tab.id = m_nextId++;
        tab.url = saved.url;
        tab.title = saved.title;
        tab.pinned = saved.pinned;
        tab.deferred = true;
        m_tabs.push_back(std::move(tab));
    }
    if (!m_tabs.empty()) setActive(std::clamp(session.activeIndex, 0, count() - 1));
}
