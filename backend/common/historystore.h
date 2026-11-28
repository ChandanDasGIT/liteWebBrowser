#pragma once

#include <string>
#include <string_view>
#include <vector>

// The pages visited, oldest first, kept in history.json in the data folder. The tabs record into
// it; the history tab shows and edits it.
class HistoryStore {
public:
    struct Visit {
        std::string url;
        std::string title;
        long long time = 0;      // seconds since 1970
    };
    static constexpr int kMaxVisits = 50000;

    // Missing or broken files leave no history.
    void load(const std::string& path);
    bool save(const std::string& path) const;

    const std::vector<Visit>& visits() const noexcept { return m_visits; }

    // Web and file pages are recorded; the new tab page and the browser's own pages are not.
    static bool isRecorded(std::string_view url);

    // A page was opened. Opening the page that was visited last again (a reload) only moves that
    // visit to now. False if nothing was recorded.
    bool add(std::string_view url, std::string_view title, long long time);
    // The title of a page arrived after it opened: its latest visit takes it.
    bool setTitle(std::string_view url, std::string_view title);

    bool removeAt(int index);
    // Every visit to the host of this address ("example.com" and its "www."); returns how many.
    int removeSite(std::string_view url);
    // Every visit at or after the time; returns how many.
    int removeSince(long long time);
    void clear() noexcept { m_visits.clear(); }

    // Drops visits older than maxAgeDays (0 keeps them all) and the oldest beyond kMaxVisits.
    // Returns how many went.
    int applyLimits(long long now, int maxAgeDays);

    // Indexes of the visits whose title or address contains the text (ignoring case), newest first.
    // Empty text: all of them.
    std::vector<int> search(std::string_view text) const;

    // The start (local midnight) of the day a time falls on.
    static long long dayStart(long long time);

private:
    std::vector<Visit> m_visits;
};
