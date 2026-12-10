#pragma once

#include "common/passwordvault.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

// The passwords CSV file other browsers export and import. Chrome, Brave and Edge write
//   name,url,username,password,note
// Firefox writes "url","username","password","httpRealm",... and Bitwarden login_uri,
// login_username, login_password. Columns are found by their header names, in any order.
namespace passwordcsv {

struct Row {
    std::string origin;       // as PasswordVault keeps it: "https://example.com"
    std::string username;
    std::string password;
};

struct Parsed {
    std::vector<Row> rows;
    int skipped = 0;          // lines without a web address or a password
};

// Empty when the text has no header with an address column and a password column.
std::optional<Parsed> read(std::string_view csv);

// Every login whose password can be decrypted, as a Chrome-style file. Logins that cannot be read
// (wrong key) are left out and counted in unreadable.
std::string write(const PasswordVault& vault, int* written, int* unreadable);

struct Result {
    std::string message;      // for the toast
    bool changed = false;     // the vault got new or changed logins
    explicit operator bool() const { return changed; }
};

// Puts the file's logins into the vault, skipping lines without a web address or password: a login
// for the same site and user name gets the file's password. text is empty when the file could not
// be read; haveKey says whether the keyring gave its key.
Result import(PasswordVault& vault, const std::optional<std::string>& text, std::string_view fileName,
              bool haveKey, long long now);

// Writes every login to path, readable by the user only. lockOk is false while the app lock
// password still has to be entered.
std::string exportTo(const PasswordVault& vault, const std::string& path, std::string_view fileName,
                     bool haveKey, bool lockOk);

} // namespace passwordcsv
