#include "passwordvault.h"

#include "common/persistence/textfile.h"

#include <algorithm>
#include <cctype>
#include <nlohmann/json.hpp>
#include <random>

namespace {

std::string toHex(const std::uint8_t* data, std::size_t size)
{
    static constexpr char digits[] = "0123456789abcdef";
    std::string out;
    for (std::size_t i = 0; i < size; ++i) {
        out += digits[data[i] >> 4];
        out += digits[data[i] & 15];
    }
    return out;
}

std::optional<std::vector<std::uint8_t>> fromHex(std::string_view hex)
{
    if (hex.size() % 2 != 0) return std::nullopt;
    std::vector<std::uint8_t> out;
    const auto value = [](char c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (std::size_t i = 0; i < hex.size(); i += 2) {
        const int high = value(hex[i]), low = value(hex[i + 1]);
        if (high < 0 || low < 0) return std::nullopt;
        out.push_back(std::uint8_t(high * 16 + low));
    }
    return out;
}

std::string lower(std::string_view text)
{
    std::string out(text);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    return out;
}

// The password is tied to its site and user name, so a password cannot be moved onto another login.
std::string associated(const PasswordVault::Login& login)
{
    return login.origin + "\n" + login.username;
}

} // namespace

void PasswordVault::load(const std::string& path)
{
    m_logins.clear();
    m_never.clear();
    const auto text = textfile::read(path);
    if (!text) return;
    const nlohmann::json json = nlohmann::json::parse(*text, nullptr, false);
    if (!json.is_object()) return;
    if (json.contains("logins") && json["logins"].is_array()) {
        for (const auto& entry : json["logins"]) {
            if (!entry.is_object()) continue;
            Login login;
            const auto text = [&](const char* key, std::string& out) {
                if (entry.contains(key) && entry[key].is_string()) out = entry[key].get<std::string>();
            };
            text("origin", login.origin);
            text("username", login.username);
            text("nonce", login.nonce);
            text("password", login.sealed);
            if (entry.contains("created") && entry["created"].is_number_integer()) login.created = entry["created"].get<long long>();
            if (entry.contains("used") && entry["used"].is_number_integer()) login.used = entry["used"].get<long long>();
            if (login.origin.empty() || login.nonce.size() != 24 || login.sealed.size() < 32) continue;
            m_logins.push_back(std::move(login));
        }
    }
    if (json.contains("never") && json["never"].is_array())
        for (const auto& origin : json["never"])
            if (origin.is_string()) m_never.push_back(origin.get<std::string>());
}

bool PasswordVault::save(const std::string& path) const
{
    nlohmann::json logins = nlohmann::json::array();
    for (const auto& login : m_logins)
        logins.push_back({{"origin", login.origin}, {"username", login.username}, {"nonce", login.nonce},
                          {"password", login.sealed}, {"created", login.created}, {"used", login.used}});
    const nlohmann::json json{{"version", 1}, {"logins", logins}, {"never", m_never}};
    return textfile::writeAtomic(path, json.dump(1) + "\n");
}

std::string PasswordVault::originOf(std::string_view url)
{
    std::size_t start = 0;
    if (url.starts_with("https://")) start = 8;
    else if (url.starts_with("http://")) start = 7;
    else return {};
    std::size_t end = url.find_first_of("/?#", start);
    if (end == std::string_view::npos) end = url.size();
    std::string host(url.substr(start, end - start));
    // Drop any "user:pass@" from the address.
    if (const auto at = host.rfind('@'); at != std::string::npos) host.erase(0, at + 1);
    if (host.empty()) return {};
    return lower(url.substr(0, start)) + lower(host);
}

bool PasswordVault::hasOrigin(std::string_view origin) const
{
    return std::any_of(m_logins.begin(), m_logins.end(), [&](const Login& l) { return l.origin == origin; });
}

std::vector<int> PasswordVault::forOrigin(std::string_view origin) const
{
    std::vector<int> found;
    for (int i = 0; i < int(m_logins.size()); ++i)
        if (m_logins[std::size_t(i)].origin == origin) found.push_back(i);
    std::stable_sort(found.begin(), found.end(), [&](int a, int b) {
        return m_logins[std::size_t(a)].used > m_logins[std::size_t(b)].used;
    });
    return found;
}

std::vector<int> PasswordVault::search(std::string_view text) const
{
    const std::string needle = lower(text);
    std::vector<int> found;
    for (int i = 0; i < int(m_logins.size()); ++i) {
        const Login& login = m_logins[std::size_t(i)];
        if (needle.empty() || lower(login.origin).find(needle) != std::string::npos
            || lower(login.username).find(needle) != std::string::npos)
            found.push_back(i);
    }
    std::stable_sort(found.begin(), found.end(), [&](int a, int b) {
        const Login& x = m_logins[std::size_t(a)];
        const Login& y = m_logins[std::size_t(b)];
        return x.origin != y.origin ? x.origin < y.origin : x.username < y.username;
    });
    return found;
}

bool PasswordVault::seal(Login& login, std::string_view password) const
{
    if (!m_key) return false;
    std::random_device random;
    chacha20poly1305::Nonce nonce{};
    for (auto& byte : nonce) byte = std::uint8_t(random() & 0xff);
    const auto sealed = chacha20poly1305::seal(*m_key, nonce, password, associated(login));
    login.nonce = toHex(nonce.data(), nonce.size());
    login.sealed = toHex(sealed.data(), sealed.size());
    return true;
}

std::optional<std::string> PasswordVault::password(int index) const
{
    if (!m_key || index < 0 || index >= int(m_logins.size())) return std::nullopt;
    const Login& login = m_logins[std::size_t(index)];
    const auto nonceBytes = fromHex(login.nonce);
    const auto sealed = fromHex(login.sealed);
    if (!nonceBytes || nonceBytes->size() != 12 || !sealed) return std::nullopt;
    chacha20poly1305::Nonce nonce{};
    std::copy(nonceBytes->begin(), nonceBytes->end(), nonce.begin());
    const auto plain = chacha20poly1305::open(*m_key, nonce, *sealed, associated(login));
    if (!plain) return std::nullopt;
    return std::string(plain->begin(), plain->end());
}

bool PasswordVault::isSaved(std::string_view origin, std::string_view username, std::string_view password) const
{
    for (int i = 0; i < int(m_logins.size()); ++i) {
        const Login& login = m_logins[std::size_t(i)];
        if (login.origin == origin && login.username == username) return this->password(i) == password;
    }
    return false;
}

PasswordVault::Saved PasswordVault::store(std::string_view origin, std::string_view username, std::string_view password,
                                          long long now)
{
    if (!m_key || origin.empty() || password.empty()) return Saved::Failed;
    for (int i = 0; i < int(m_logins.size()); ++i) {
        Login& login = m_logins[std::size_t(i)];
        if (login.origin != origin || login.username != username) continue;
        if (this->password(i) == password) {
            login.used = now;
            return Saved::Same;
        }
        if (!seal(login, password)) return Saved::Failed;
        login.used = now;
        return Saved::Updated;
    }
    Login login{std::string(origin), std::string(username), {}, {}, now, now};
    if (!seal(login, password)) return Saved::Failed;
    m_logins.push_back(std::move(login));
    return Saved::Added;
}

bool PasswordVault::update(int index, std::string_view username, std::string_view password)
{
    if (!m_key || index < 0 || index >= int(m_logins.size()) || password.empty()) return false;
    Login changed = m_logins[std::size_t(index)];
    changed.username = std::string(username);
    if (!seal(changed, password)) return false;
    m_logins[std::size_t(index)] = std::move(changed);
    return true;
}

bool PasswordVault::remove(int index)
{
    if (index < 0 || index >= int(m_logins.size())) return false;
    m_logins.erase(m_logins.begin() + index);
    return true;
}

void PasswordVault::markUsed(int index, long long now)
{
    if (index >= 0 && index < int(m_logins.size())) m_logins[std::size_t(index)].used = now;
}

bool PasswordVault::isNever(std::string_view origin) const
{
    return std::find(m_never.begin(), m_never.end(), origin) != m_never.end();
}

bool PasswordVault::addNever(std::string_view origin)
{
    if (origin.empty() || isNever(origin)) return false;
    m_never.emplace_back(origin);
    return true;
}

bool PasswordVault::removeNever(std::string_view origin)
{
    const auto before = m_never.size();
    std::erase(m_never, std::string(origin));
    return m_never.size() != before;
}
