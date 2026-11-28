#pragma once

#include "common/chacha20poly1305.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

// The saved logins, kept in passwords.json in the data folder. Each password is encrypted on its
// own with ChaCha20-Poly1305 under a key that lives in the system keyring (as Brave does on Linux);
// sites and user names are stored as they are, so the list shows without the key.
class PasswordVault {
public:
    struct Login {
        std::string origin;       // "https://example.com" (scheme, host, port)
        std::string username;
        std::string nonce;        // hex, 12 bytes
        std::string sealed;       // hex: encrypted password + tag
        long long created = 0;
        long long used = 0;       // last filled in or saved
    };
    enum class Saved { Added, Updated, Same, Failed };

    // Missing or broken files leave no logins.
    void load(const std::string& path);
    bool save(const std::string& path) const;

    void setKey(const chacha20poly1305::Key& key) noexcept { m_key = key; }
    bool hasKey() const noexcept { return m_key.has_value(); }

    const std::vector<Login>& logins() const noexcept { return m_logins; }
    // The site part of an address, "" for pages that get no passwords (not http/https).
    static std::string originOf(std::string_view url);
    bool hasOrigin(std::string_view origin) const;
    // That site's logins, last used first.
    std::vector<int> forOrigin(std::string_view origin) const;
    // Logins whose site or user name contains the text (ignoring case), by site.
    std::vector<int> search(std::string_view text) const;

    // Needs the key. Empty if it cannot be decrypted (no key, wrong key, changed file).
    std::optional<std::string> password(int index) const;
    // Whether a login for that site and user already holds this password (needs the key).
    bool isSaved(std::string_view origin, std::string_view username, std::string_view password) const;

    // Adds a login, or replaces the password of the same site and user name. Needs the key.
    Saved store(std::string_view origin, std::string_view username, std::string_view password, long long now);
    bool update(int index, std::string_view username, std::string_view password);
    bool remove(int index);
    void markUsed(int index, long long now);

    // Sites the user said "never" for.
    const std::vector<std::string>& never() const noexcept { return m_never; }
    bool isNever(std::string_view origin) const;
    bool addNever(std::string_view origin);
    bool removeNever(std::string_view origin);

private:
    bool seal(Login& login, std::string_view password) const;

    std::vector<Login> m_logins;
    std::vector<std::string> m_never;
    std::optional<chacha20poly1305::Key> m_key;
};
