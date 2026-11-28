#pragma once

#include "common/session/sessionstore.h"

#include <string>
#include <string_view>
#include <vector>

// The open tabs of a window: their order, which one is active, and what each shows.
// The horizontal tab strip and the vertical tab sidebar both draw this same list.
// Pinned tabs always come first.
class TabBar {
public:
    struct Tab {
        int id = 0;
        std::string url;
        std::string title;
        std::string iconUrl;
        bool loading = false;
        bool pinned = false;
        bool audible = false;
        bool muted = false;
        bool deferred = false;   // restored but not loaded yet: loads when first shown
    };

    static constexpr std::string_view kNewTabUrl = "about:blank";
    static bool isNewTabPage(std::string_view url) { return url.empty() || url == kNewTabUrl; }

    // Pages of the browser's own, each in a tab: the settings ("browser://settings", or
    // "browser://settings/<page>"), the bookmark manager ("browser://bookmarks"), the history, the
    // saved passwords and the user scripts.
    // The web view of such a tab never loads the address; the page is shown in its place.
    static constexpr std::string_view kSettingsUrl = "browser://settings";
    static constexpr std::string_view kBookmarksUrl = "browser://bookmarks";
    static constexpr std::string_view kHistoryUrl = "browser://history";
    static constexpr std::string_view kPasswordsUrl = "browser://passwords";
    static constexpr std::string_view kScriptsUrl = "browser://scripts";
    static bool isSettingsPage(std::string_view url) { return isPageOf(url, kSettingsUrl); }
    static bool isBookmarksPage(std::string_view url) { return isPageOf(url, kBookmarksUrl); }
    static bool isHistoryPage(std::string_view url) { return isPageOf(url, kHistoryUrl); }
    static bool isPasswordsPage(std::string_view url) { return isPageOf(url, kPasswordsUrl); }
    static bool isScriptsPage(std::string_view url) { return isPageOf(url, kScriptsUrl); }
    static bool isInternalPage(std::string_view url)
    {
        return isSettingsPage(url) || isBookmarksPage(url) || isHistoryPage(url) || isPasswordsPage(url)
            || isScriptsPage(url);
    }
    // The address is base itself or base followed by "/...".
    static bool isPageOf(std::string_view url, std::string_view base);

    // ---- opening ----
    // A new tab at the end ("+" button, Ctrl+T). Returns its index.
    int openAtEnd(std::string url, bool activate = true);
    // A tab opened from a link of the active page: placed right after the tabs already opened
    // from that page, so a row of opened links stays in reading order. Returns its index.
    int openFromActive(std::string url, bool activate);
    // A copy of the tab, right after it. Returns its index, or -1.
    int duplicate(int id);
    // Brings back the last closed tab where it was. Returns its index, or -1 if none.
    int reopenClosed();
    bool hasClosed() const noexcept { return !m_closed.empty(); }

    // ---- closing ----
    // Removes the tab. Returns its old index, or -1 if there was no such tab.
    // If it was active, the tab to its right becomes active (or the left one at the end).
    int close(int id);
    std::vector<int> otherUnpinnedIds(int id) const;   // "Close other tabs" (pinned ones stay)
    std::vector<int> idsRightOf(int id) const;         // "Close tabs to the right"

    // ---- switching and moving ----
    bool activate(int id);
    bool activateIndex(int index);
    void activateNext();
    void activatePrevious();
    // Moves stay inside their group: pinned among pinned, others among others.
    bool canMove(int from, int to) const;
    bool move(int from, int to);
    // Where the tab ends up when (un)pinned, or -1 if nothing would change.
    int pinTarget(int id, bool pinned) const;
    bool setPinned(int id, bool pinned);

    // ---- reports from the page (each returns the tab's index if something changed, else -1) ----
    int setUrl(int id, std::string url);
    int setTitle(int id, std::string title);
    int setIconUrl(int id, std::string iconUrl);
    int setLoading(int id, bool loading);
    int setAudible(int id, bool audible);
    int setMuted(int id, bool muted);

    // ---- reading ----
    int count() const noexcept { return static_cast<int>(m_tabs.size()); }
    int pinnedCount() const noexcept;
    const Tab& at(int index) const { return m_tabs.at(static_cast<std::size_t>(index)); }
    int indexOf(int id) const;
    // The first tab showing the page (kSettingsUrl, kBookmarksUrl), -1 if none.
    int firstIndexOfPage(std::string_view base) const;
    int activeIndex() const noexcept { return m_activeIndex; }
    int activeId() const noexcept { return m_activeIndex < 0 ? -1 : m_tabs[static_cast<std::size_t>(m_activeIndex)].id; }

    // The page title, or its host while there is none, or "New Tab" for an empty page.
    static std::string displayTitle(const Tab& tab);

    // ---- session ----
    SessionStore::Session session() const;
    // Replaces every tab. All but the active one wait to load until they are first shown.
    void restore(const SessionStore::Session& session);

private:
    struct ClosedTab {
        std::string url;
        std::string title;
        int index = 0;
        bool pinned = false;
    };

    int insert(int index, Tab tab, bool activate);
    void setActive(int index);

    std::vector<Tab> m_tabs;
    std::vector<ClosedTab> m_closed;
    int m_activeIndex = -1;
    int m_nextId = 1;
    // Links opened from the active tab go after this many earlier ones (reset when switching tabs).
    int m_openedFromActive = 0;
};
