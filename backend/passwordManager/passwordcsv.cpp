#include "passwordcsv.h"

#include "common/persistence/textfile.h"

#include <algorithm>
#include <cctype>

namespace passwordcsv {

namespace {

// RFC 4180: fields in double quotes may hold commas, line breaks and doubled quotes.
std::vector<std::vector<std::string>> parseRecords(std::string_view text)
{
    if (text.starts_with("\xEF\xBB\xBF")) text.remove_prefix(3);
    std::vector<std::vector<std::string>> records;
    std::vector<std::string> record;
    std::string field;
    bool quoted = false;
    bool any = false;     // the current record has content (a blank line is no record)
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (quoted) {
            if (c == '"' && i + 1 < text.size() && text[i + 1] == '"') {
                field += '"';
                ++i;
            } else if (c == '"') {
                quoted = false;
            } else {
                field += c;
            }
            continue;
        }
        if (c == '"') {
            quoted = true;
            any = true;
        } else if (c == ',') {
            record.push_back(std::move(field));
            field.clear();
            any = true;
        } else if (c == '\n' || c == '\r') {
            if (c == '\r' && i + 1 < text.size() && text[i + 1] == '\n') ++i;
            if (any || !field.empty()) {
                record.push_back(std::move(field));
                records.push_back(std::move(record));
            }
            record.clear();
            field.clear();
            any = false;
        } else {
            field += c;
            any = true;
        }
    }
    if (any || !field.empty()) {
        record.push_back(std::move(field));
        records.push_back(std::move(record));
    }
    return records;
}

std::string lowerTrimmed(std::string_view text)
{
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) text.remove_prefix(1);
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) text.remove_suffix(1);
    std::string out(text);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    return out;
}

int column(const std::vector<std::string>& header, std::initializer_list<std::string_view> names)
{
    for (const std::string_view name : names)
        for (std::size_t i = 0; i < header.size(); ++i)
            if (lowerTrimmed(header[i]) == name) return int(i);
    return -1;
}

std::string field(const std::vector<std::string>& record, int index)
{
    return index >= 0 && std::size_t(index) < record.size() ? record[std::size_t(index)] : std::string();
}

std::string quote(std::string_view value)
{
    const bool needs = value.find_first_of(",\"\r\n") != std::string_view::npos
                       || (!value.empty() && (value.front() == ' ' || value.back() == ' '));
    if (!needs) return std::string(value);
    std::string out = "\"";
    for (const char c : value) {
        if (c == '"') out += '"';
        out += c;
    }
    return out + '"';
}

std::string passwords(int n)
{
    return n == 1 ? "1 password" : std::to_string(n) + " passwords";
}

constexpr std::string_view kNoKey = "The keyring gave no key; nothing was ";

} // namespace

std::optional<Parsed> read(std::string_view csv)
{
    const auto records = parseRecords(csv);
    if (records.empty()) return std::nullopt;
    const auto& header = records.front();
    const int url = column(header, {"url", "login_uri", "origin_url", "origin", "website"});
    const int user = column(header, {"username", "login_username", "user", "login"});
    const int pass = column(header, {"password", "login_password"});
    if (url < 0 || pass < 0) return std::nullopt;

    Parsed parsed;
    for (std::size_t i = 1; i < records.size(); ++i) {
        Row row{PasswordVault::originOf(field(records[i], url)), field(records[i], user), field(records[i], pass)};
        if (row.origin.empty() || row.password.empty()) {
            ++parsed.skipped;
            continue;
        }
        parsed.rows.push_back(std::move(row));
    }
    return parsed;
}

std::string write(const PasswordVault& vault, int* written, int* unreadable)
{
    int ok = 0;
    int bad = 0;
    std::string out = "name,url,username,password,note\n";
    const auto& logins = vault.logins();
    for (int i = 0; i < int(logins.size()); ++i) {
        const auto password = vault.password(i);
        if (!password) {
            ++bad;
            continue;
        }
        const auto& login = logins[std::size_t(i)];
        const std::size_t scheme = login.origin.find("://");
        const std::string name = scheme == std::string::npos ? login.origin : login.origin.substr(scheme + 3);
        out += quote(name) + ',' + quote(login.origin + "/") + ',' + quote(login.username) + ',' + quote(*password) + ",\n";
        ++ok;
    }
    if (written) *written = ok;
    if (unreadable) *unreadable = bad;
    return out;
}

Result import(PasswordVault& vault, const std::optional<std::string>& text, std::string_view fileName,
              bool haveKey, long long now)
{
    const std::string name(fileName);
    if (!text) return {"Could not read " + name + ".", false};
    const auto parsed = read(*text);
    if (!parsed) return {name + " has no url and password columns.", false};
    if (parsed->rows.empty()) return {"No passwords found in " + name + ".", false};
    if (!haveKey) return {std::string(kNoKey) + "imported.", false};

    int added = 0, updated = 0, same = 0, failed = 0;
    for (const Row& row : parsed->rows) {
        switch (vault.store(row.origin, row.username, row.password, now)) {
        case PasswordVault::Saved::Added: ++added; break;
        case PasswordVault::Saved::Updated: ++updated; break;
        case PasswordVault::Saved::Same: ++same; break;
        case PasswordVault::Saved::Failed: ++failed; break;
        }
    }

    std::vector<std::string> parts;
    if (added > 0) parts.push_back(std::to_string(added) + " new");
    if (updated > 0) parts.push_back(std::to_string(updated) + " updated");
    if (same > 0) parts.push_back(std::to_string(same) + " already saved");
    if (failed > 0) parts.push_back(std::to_string(failed) + " could not be saved");
    if (parsed->skipped > 0) parts.push_back(std::to_string(parsed->skipped) + " skipped");
    std::string message = "From " + name + ": ";
    for (std::size_t i = 0; i < parts.size(); ++i) message += (i > 0 ? ", " : "") + parts[i];
    return {message + ".", added + updated > 0};
}

std::string exportTo(const PasswordVault& vault, const std::string& path, std::string_view fileName,
                     bool haveKey, bool lockOk)
{
    if (!lockOk) return "Enter the app lock password first.";
    if (vault.logins().empty()) return "There are no saved passwords to export.";
    if (!haveKey) return std::string(kNoKey) + "exported.";
    int written = 0;
    int unreadable = 0;
    const std::string csv = write(vault, &written, &unreadable);
    if (written == 0) return "No saved password could be read (the keyring's key does not match).";
    if (!textfile::writeAtomic(path, csv, true)) return "Could not write " + std::string(fileName) + ".";
    std::string message = "Exported " + passwords(written) + " to " + std::string(fileName) + " (not encrypted)";
    if (unreadable > 0) message += "; " + std::to_string(unreadable) + " unreadable left out";
    return message + ".";
}

} // namespace passwordcsv
