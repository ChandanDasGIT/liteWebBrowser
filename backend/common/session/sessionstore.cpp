#include "sessionstore.h"

#include "common/persistence/textfile.h"

#include <algorithm>
#include <nlohmann/json.hpp>

bool SessionStore::save(const std::string& path, const Session& session)
{
    if (path.empty()) return false;
    nlohmann::json tabs = nlohmann::json::array();
    for (const auto& tab : session.tabs)
        tabs.push_back({{"url", tab.url}, {"title", tab.title}, {"pinned", tab.pinned}});
    const nlohmann::json json{{"version", 1}, {"activeIndex", session.activeIndex}, {"tabs", tabs}};
    return textfile::writeAtomic(path, json.dump(1) + "\n");
}

std::optional<SessionStore::Session> SessionStore::load(const std::string& path)
{
    if (path.empty()) return std::nullopt;
    const auto text = textfile::read(path);
    if (!text) return std::nullopt;
    const nlohmann::json json = nlohmann::json::parse(*text, nullptr, false);
    if (!json.is_object() || !json.contains("tabs") || !json["tabs"].is_array()) return std::nullopt;

    Session session;
    for (const auto& entry : json["tabs"]) {
        if (!entry.is_object() || !entry.contains("url") || !entry["url"].is_string()) continue;
        SavedTab tab;
        tab.url = entry["url"].get<std::string>();
        if (entry.contains("title") && entry["title"].is_string()) tab.title = entry["title"].get<std::string>();
        if (entry.contains("pinned") && entry["pinned"].is_boolean()) tab.pinned = entry["pinned"].get<bool>();
        session.tabs.push_back(std::move(tab));
    }
    if (session.tabs.empty()) return std::nullopt;

    // Pinned tabs always lead the strip.
    std::stable_partition(session.tabs.begin(), session.tabs.end(), [](const SavedTab& tab) { return tab.pinned; });
    if (json.contains("activeIndex") && json["activeIndex"].is_number_integer())
        session.activeIndex = std::clamp(json["activeIndex"].get<int>(), 0, int(session.tabs.size()) - 1);
    return session;
}
