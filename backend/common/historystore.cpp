#include "historystore.h"

#include "common/persistence/textfile.h"
#include "common/url/urlutils.h"

#include <algorithm>
#include <cctype>
#include <ctime>
#include <nlohmann/json.hpp>

namespace {

std::string lower(std::string_view text)
{
    std::string out(text);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    return out;
}

} // namespace

void HistoryStore::load(const std::string& path)
{
    m_visits.clear();
    const auto text = textfile::read(path);
    if (!text) return;
    const nlohmann::json json = nlohmann::json::parse(*text, nullptr, false);
    if (!json.is_object() || !json.contains("visits") || !json["visits"].is_array()) return;
    for (const auto& entry : json["visits"]) {
        if (!entry.is_array() || entry.size() != 3 || !entry[0].is_string() || !entry[1].is_string()
            || !entry[2].is_number_integer())
            continue;
        m_visits.push_back({entry[0].get<std::string>(), entry[1].get<std::string>(), entry[2].get<long long>()});
    }
    std::stable_sort(m_visits.begin(), m_visits.end(), [](const Visit& a, const Visit& b) { return a.time < b.time; });
}

bool HistoryStore::save(const std::string& path) const
{
    // [address, title, time] rows keep a long history small.
    nlohmann::json visits = nlohmann::json::array();
    for (const auto& visit : m_visits) visits.push_back(nlohmann::json::array({visit.url, visit.title, visit.time}));
    const nlohmann::json json{{"version", 1}, {"visits", visits}};
    return textfile::writeAtomic(path, json.dump() + "\n");
}

bool HistoryStore::isRecorded(std::string_view url)
{
    return url.starts_with("http://") || url.starts_with("https://") || url.starts_with("file://");
}

bool HistoryStore::add(std::string_view url, std::string_view title, long long time)
{
    if (!isRecorded(url)) return false;
    if (!m_visits.empty() && m_visits.back().url == url) {
        m_visits.back().time = std::max(m_visits.back().time, time);
        if (!title.empty()) m_visits.back().title = std::string(title);
        return true;
    }
    m_visits.push_back({std::string(url), std::string(title), time});
    if (int(m_visits.size()) > kMaxVisits) m_visits.erase(m_visits.begin());
    return true;
}

bool HistoryStore::setTitle(std::string_view url, std::string_view title)
{
    if (title.empty()) return false;
    for (auto it = m_visits.rbegin(); it != m_visits.rend(); ++it) {
        if (it->url != url) continue;
        if (it->title == title) return false;
        it->title = std::string(title);
        return true;
    }
    return false;
}

bool HistoryStore::removeAt(int index)
{
    if (index < 0 || index >= int(m_visits.size())) return false;
    m_visits.erase(m_visits.begin() + index);
    return true;
}

int HistoryStore::removeSite(std::string_view url)
{
    const std::string host = urlutils::hostOf(url);
    const auto before = m_visits.size();
    std::erase_if(m_visits, [&](const Visit& visit) {
        return host.empty() ? visit.url == url : urlutils::hostOf(visit.url) == host;
    });
    return int(before - m_visits.size());
}

int HistoryStore::removeSince(long long time)
{
    const auto before = m_visits.size();
    std::erase_if(m_visits, [time](const Visit& visit) { return visit.time >= time; });
    return int(before - m_visits.size());
}

int HistoryStore::applyLimits(long long now, int maxAgeDays)
{
    const auto before = m_visits.size();
    if (maxAgeDays > 0) {
        const long long oldest = now - static_cast<long long>(maxAgeDays) * 24 * 3600;
        std::erase_if(m_visits, [oldest](const Visit& visit) { return visit.time < oldest; });
    }
    if (int(m_visits.size()) > kMaxVisits) m_visits.erase(m_visits.begin(), m_visits.end() - kMaxVisits);
    return int(before - m_visits.size());
}

std::vector<int> HistoryStore::search(std::string_view text) const
{
    const std::string needle = lower(urlutils::trim(text));
    std::vector<int> found;
    for (int i = int(m_visits.size()) - 1; i >= 0; --i) {
        const Visit& visit = m_visits[std::size_t(i)];
        if (needle.empty() || lower(visit.title).find(needle) != std::string::npos
            || lower(visit.url).find(needle) != std::string::npos)
            found.push_back(i);
    }
    return found;
}

long long HistoryStore::dayStart(long long time)
{
    const std::time_t seconds = static_cast<std::time_t>(time);
    std::tm local{};
    localtime_r(&seconds, &local);
    local.tm_hour = 0;
    local.tm_min = 0;
    local.tm_sec = 0;
    local.tm_isdst = -1;
    return static_cast<long long>(std::mktime(&local));
}
