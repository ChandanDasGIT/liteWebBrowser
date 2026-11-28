#include "shortcuts.h"

#include "common/persistence/textfile.h"
#include "common/url/urlutils.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <nlohmann/json.hpp>

void Shortcuts::load(const std::string& path)
{
    m_list.clear();
    const auto text = textfile::read(path);
    if (!text) return;
    const nlohmann::json json = nlohmann::json::parse(*text, nullptr, false);
    if (!json.is_object() || !json.contains("shortcuts") || !json["shortcuts"].is_array()) return;
    for (const auto& entry : json["shortcuts"]) {
        if (full()) break;
        if (!entry.is_object() || !entry.contains("url") || !entry["url"].is_string()) continue;
        const std::string url = entry["url"].get<std::string>();
        if (url.empty()) continue;
        const std::string title = entry.contains("title") && entry["title"].is_string() ? entry["title"].get<std::string>() : "";
        m_list.push_back(make(title, url));
        if (entry.contains("icon") && entry["icon"].is_string()) {
            // Only the file name: older files kept the whole path.
            const std::string icon = entry["icon"].get<std::string>();
            m_list.back().iconFile = icon.substr(icon.find_last_of('/') + 1);
        }
    }
}

bool Shortcuts::save(const std::string& path) const
{
    nlohmann::json list = nlohmann::json::array();
    for (const auto& shortcut : m_list) {
        nlohmann::json entry{{"title", shortcut.title}, {"url", shortcut.url}};
        if (!shortcut.iconFile.empty()) entry["icon"] = shortcut.iconFile;
        list.push_back(std::move(entry));
    }
    const nlohmann::json json{{"version", 1}, {"shortcuts", list}};
    return textfile::writeAtomic(path, json.dump(1) + "\n");
}

Shortcuts::Shortcut Shortcuts::make(std::string_view title, const std::string& url)
{
    std::string name = urlutils::trim(title);
    if (name.empty()) {
        name = urlutils::hostOf(url);
        if (name.empty()) name = url;
    }
    return {std::move(name), url, {}};
}

bool Shortcuts::add(std::string_view title, std::string_view address)
{
    const std::string url = normalize(address);
    if (url.empty() || full()) return false;
    m_list.push_back(make(title, url));
    return true;
}

bool Shortcuts::edit(int index, std::string_view title, std::string_view address)
{
    const std::string url = normalize(address);
    if (url.empty() || index < 0 || index >= int(m_list.size())) return false;
    Shortcut& shortcut = m_list[std::size_t(index)];
    const bool sameSite = urlutils::hostOf(shortcut.url) == urlutils::hostOf(url) && shortcut.url.starts_with("http");
    std::string icon = sameSite ? shortcut.iconFile : std::string();
    shortcut = make(title, url);
    shortcut.iconFile = std::move(icon);
    return true;
}

bool Shortcuts::sameSite(const Shortcut& shortcut, std::string_view pageUrl)
{
    // File pages have no host: those match on the whole address.
    const std::string host = urlutils::hostOf(pageUrl);
    return host.empty() ? shortcut.url == pageUrl : urlutils::hostOf(shortcut.url) == host;
}

bool Shortcuts::hasSite(std::string_view pageUrl) const
{
    return std::any_of(m_list.begin(), m_list.end(), [&](const Shortcut& s) { return sameSite(s, pageUrl); });
}

std::string Shortcuts::iconFileName(std::string_view pageUrl)
{
    const std::string host = urlutils::hostOf(pageUrl);
    const bool plain = !host.empty() && std::all_of(host.begin(), host.end(), [](unsigned char c) {
        return std::isalnum(c) || c == '.' || c == '-';
    });
    if (plain) return host + ".png";
    // FNV-1a, so the name stays the same from run to run.
    std::uint64_t hash = 1469598103934665603ULL;
    for (unsigned char c : pageUrl) hash = (hash ^ c) * 1099511628211ULL;
    static constexpr char digits[] = "0123456789abcdef";
    std::string name = "page-";
    for (int shift = 60; shift >= 0; shift -= 4) name += digits[(hash >> shift) & 15];
    return name + ".png";
}

bool Shortcuts::setIcon(std::string_view pageUrl, std::string_view iconFile)
{
    if (iconFile.empty()) return false;
    bool changed = false;
    for (auto& shortcut : m_list) {
        if (!sameSite(shortcut, pageUrl) || shortcut.iconFile == iconFile) continue;
        shortcut.iconFile = std::string(iconFile);
        changed = true;
    }
    return changed;
}

bool Shortcuts::remove(int index)
{
    if (index < 0 || index >= int(m_list.size())) return false;
    m_list.erase(m_list.begin() + index);
    return true;
}

bool Shortcuts::move(int from, int to)
{
    const int count = int(m_list.size());
    if (from < 0 || from >= count || to < 0 || to >= count || from == to) return false;
    Shortcut moved = std::move(m_list[std::size_t(from)]);
    m_list.erase(m_list.begin() + from);
    m_list.insert(m_list.begin() + to, std::move(moved));
    return true;
}

std::string Shortcuts::normalize(std::string_view address)
{
    const std::string text = urlutils::trim(address);
    if (text.empty() || text.find(' ') != std::string::npos) return {};
    if (urlutils::hasScheme(text)) return text;
    return "https://" + text;
}

std::string Shortcuts::letter(std::string_view title)
{
    if (title.empty()) return "?";
    const unsigned char first = static_cast<unsigned char>(title[0]);
    if (first < 0x80) return std::string(1, char(std::toupper(first)));
    // A multi-byte character: keep all its bytes.
    std::size_t length = first >= 0xF0 ? 4 : first >= 0xE0 ? 3 : 2;
    return std::string(title.substr(0, std::min(length, title.size())));
}
