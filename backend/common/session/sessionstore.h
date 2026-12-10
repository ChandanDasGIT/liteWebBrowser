#pragma once

#include <optional>
#include <string>
#include <vector>

// The open tabs, saved so the next start can bring them back (session.json in the data folder).
// An empty path (a private window's) saves and loads nothing.
class SessionStore {
public:
    struct SavedTab {
        std::string url;
        std::string title;
        bool pinned = false;
    };
    struct Session {
        std::vector<SavedTab> tabs;
        int activeIndex = 0;
    };

    static bool save(const std::string& path, const Session& session);
    static std::optional<Session> load(const std::string& path);
};
