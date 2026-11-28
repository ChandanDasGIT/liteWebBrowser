#include "gmrules.h"

#include "common/persistence/textfile.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <nlohmann/json.hpp>

namespace gmrules {

namespace {

std::string lower(std::string_view text)
{
    std::string out(text);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    return out;
}

bool sameOrSubdomain(std::string_view host, std::string_view domain)
{
    if (domain.empty()) return false;
    if (host == domain) return true;
    return host.size() > domain.size() && host.ends_with(domain) && host[host.size() - domain.size() - 1] == '.';
}

std::size_t lineCount(std::string_view text)
{
    return std::size_t(std::count(text.begin(), text.end(), '\n'));
}

std::string escapeRegex(std::string_view text, bool starIsWildcard)
{
    std::string out;
    for (char c : text) {
        if (starIsWildcard && c == '*') {
            out += ".*";
            continue;
        }
        if (std::string_view("\\^$.|?*+()[]{}/").find(c) != std::string_view::npos) out += '\\';
        out += c;
    }
    return out;
}

bool isRegexRule(std::string_view rule)
{
    if (rule.size() < 3 || rule.front() != '/') return false;
    const auto last = rule.rfind('/');
    if (last == 0) return false;
    return rule.substr(last + 1).find_first_not_of("gimsuy") == std::string_view::npos;
}

// The part of the source before the script itself, for a script without GM functions.
std::string plainPrefix(std::string_view source, const userscriptheader::Header& header,
                        const std::vector<std::string_view>& requireSources)
{
    const bool own = ownSiteMatching(header);
    if (requireSources.empty() && !own) return {};
    std::string out = headerForQt(source, header);
    out += "\n";
    if (own) out += ";(function () {\nif (!(" + siteCheck(header) + ")) return;\n";
    for (const auto& require : requireSources) {
        out += require;
        out += "\n;\n";
    }
    return out;
}

} // namespace

const std::vector<Function>& functions()
{
    static const std::vector<Function> list{
        {"GM_xmlhttpRequest", "xmlHttpRequest"},
        {"GM_addStyle", "addStyle"},
        {"GM_addElement", "addElement"},
        {"GM_log", "log"},
        {"GM_getValue", "getValue"},
        {"GM_setValue", "setValue"},
        {"GM_deleteValue", "deleteValue"},
        {"GM_listValues", "listValues"},
        {"GM_getValues", "getValues"},
        {"GM_setValues", "setValues"},
        {"GM_deleteValues", "deleteValues"},
        {"GM_setClipboard", "setClipboard"},
        {"GM_openInTab", "openInTab"},
    };
    return list;
}

bool granted(const userscriptheader::Header& header, const Function& function)
{
    const std::string underscore = lower(function.underscore);
    const std::string dotted = "gm." + lower(function.dotted);
    for (const auto& grant : header.grants) {
        const std::string name = lower(grant);
        if (name == underscore || name == dotted) return true;
    }
    return false;
}

bool hostAllowed(const userscriptheader::Header& header, std::string_view host, std::string_view pageHost)
{
    const std::string target = lower(host);
    const std::string page = lower(pageHost);
    if (target.empty()) return false;
    if (target == page) return true;
    for (const auto& entry : header.connects) {
        std::string_view rule = entry;
        if (rule == "*") return true;
        if (rule == "self") {
            if (target == page) return true;
            continue;
        }
        if (rule.starts_with("*.")) rule.remove_prefix(2);
        if (sameOrSubdomain(target, lower(rule))) return true;
    }
    return false;
}

std::string requireFileName(std::string_view url)
{
    std::uint64_t hash = 14695981039346656037ull;     // FNV-1a
    for (unsigned char c : url) {
        hash ^= c;
        hash *= 1099511628211ull;
    }
    char name[32];
    std::snprintf(name, sizeof name, "%016llx.js", static_cast<unsigned long long>(hash));
    return name;
}

// ---------------------------------------------------------------- where a script runs

std::string matchRegex(std::string_view pattern)
{
    if (pattern == "<all_urls>") return "^(?:https?|file|ftp)://.*$";
    const auto schemeEnd = pattern.find("://");
    if (schemeEnd == std::string_view::npos) return {};
    const std::string_view scheme = pattern.substr(0, schemeEnd);
    const std::string_view rest = pattern.substr(schemeEnd + 3);
    const auto slash = rest.find('/');
    if (slash == std::string_view::npos) return {};
    const std::string_view host = rest.substr(0, slash);
    const std::string_view path = rest.substr(slash);

    std::string out = "^";
    out += scheme == "*" ? "https?" : escapeRegex(scheme, false);
    out += "://";
    if (host == "*") out += "[^/]*";
    else if (host.starts_with("*.")) out += "(?:[^/]*\\.)?" + escapeRegex(host.substr(2), false);
    else out += escapeRegex(host, false);
    if (host.find(':') == std::string_view::npos) out += "(?::\\d+)?";
    out += escapeRegex(path, true);
    out += "$";
    return out;
}

std::string includeRegex(std::string_view pattern)
{
    if (isRegexRule(pattern)) return std::string(pattern.substr(1, pattern.rfind('/') - 1));
    if (pattern.empty()) return {};
    std::string out = "^";
    std::size_t pos = 0;
    while (pos < pattern.size()) {
        // ".tld": any top-level domain, as in Greasemonkey.
        if (pattern.compare(pos, 4, ".tld") == 0 && (pos + 4 == pattern.size() || pattern[pos + 4] == '/' || pattern[pos + 4] == ':')) {
            out += "\\.[a-z]{2,}(?:\\.[a-z]{2,})?";
            pos += 4;
            continue;
        }
        out += escapeRegex(pattern.substr(pos, 1), true);
        ++pos;
    }
    out += "$";
    return out;
}

bool ownSiteMatching(const userscriptheader::Header& header)
{
    if (!header.includes.empty()) return true;
    for (const auto& rule : header.excludes)
        if (isRegexRule(rule)) return true;
    return false;
}

std::string siteCheck(const userscriptheader::Header& header)
{
    nlohmann::json sites = nlohmann::json::array();
    nlohmann::json excludes = nlohmann::json::array();
    // A pattern that cannot be read matches nothing (never: everything).
    for (const auto& rule : header.matches) {
        const std::string regex = matchRegex(rule);
        sites.push_back(regex.empty() ? "(?!)" : regex);
    }
    for (const auto& rule : header.includes) {
        const std::string regex = includeRegex(rule);
        sites.push_back(regex.empty() ? "(?!)" : regex);
    }
    for (const auto& rule : header.excludes) {
        const std::string regex = includeRegex(rule);
        if (!regex.empty()) excludes.push_back(regex);
    }
    return "(function (u) { u = String(u).split('#')[0]; "
           "function test(r) { try { return new RegExp(r, 'i').test(u); } catch (e) { return false; } } "
           "var sites = " + sites.dump() + ", excludes = " + excludes.dump() + "; "
           "return (sites.length === 0 || sites.some(test)) && !excludes.some(test); })(location.href)";
}

std::string headerForQt(std::string_view source, const userscriptheader::Header& header)
{
    const std::string_view meta = userscriptheader::block(source);
    if (!ownSiteMatching(header)) return std::string(meta);
    std::string out;
    std::size_t pos = 0;
    while (pos < meta.size()) {
        std::size_t end = meta.find('\n', pos);
        if (end == std::string_view::npos) end = meta.size();
        const std::string_view line = meta.substr(pos, end - pos);
        pos = end + 1;
        std::string_view key = line;
        if (key.starts_with("//")) key.remove_prefix(2);
        key.remove_prefix(std::min(key.size(), key.find_first_not_of(" \t")));
        const bool site = key.starts_with("@match") || key.starts_with("@include") || key.starts_with("@exclude");
        if (site) continue;
        out += line;
        out += '\n';
    }
    if (!out.empty()) out.pop_back();
    return out;
}

// ---------------------------------------------------------------- values

bool Values::load(const std::string& path)
{
    m_values.clear();
    const auto text = textfile::read(path);
    if (!text) return false;
    const nlohmann::json json = nlohmann::json::parse(*text, nullptr, false);
    if (!json.is_object() || !json.contains("scripts") || !json["scripts"].is_object()) return false;
    for (const auto& [file, values] : json["scripts"].items()) {
        if (!values.is_object()) continue;
        for (const auto& [key, value] : values.items()) m_values[file][key] = value.dump();
    }
    return true;
}

bool Values::save(const std::string& path) const
{
    nlohmann::json scripts = nlohmann::json::object();
    for (const auto& [file, values] : m_values) {
        nlohmann::json object = nlohmann::json::object();
        for (const auto& [key, value] : values) object[key] = nlohmann::json::parse(value, nullptr, false);
        scripts[file] = std::move(object);
    }
    const nlohmann::json json{{"version", 1}, {"scripts", scripts}};
    return textfile::writeAtomic(path, json.dump(1) + "\n");
}

std::string Values::of(std::string_view file) const
{
    const auto found = m_values.find(file);
    if (found == m_values.end()) return "{}";
    nlohmann::json object = nlohmann::json::object();
    for (const auto& [key, value] : found->second) object[key] = nlohmann::json::parse(value, nullptr, false);
    return object.dump();
}

bool Values::set(std::string_view file, std::string_view key, std::string_view valueJson)
{
    const nlohmann::json value = nlohmann::json::parse(valueJson, nullptr, false);
    if (value.is_discarded()) return false;
    m_values[std::string(file)][std::string(key)] = value.dump();
    return true;
}

bool Values::remove(std::string_view file, std::string_view key)
{
    const auto found = m_values.find(file);
    if (found == m_values.end()) return false;
    const bool removed = found->second.erase(std::string(key)) > 0;
    if (found->second.empty()) m_values.erase(found);
    return removed;
}

bool Values::keepOnly(const std::vector<std::string>& files)
{
    bool changed = false;
    for (auto it = m_values.begin(); it != m_values.end();) {
        if (std::find(files.begin(), files.end(), it->first) == files.end()) {
            it = m_values.erase(it);
            changed = true;
        } else {
            ++it;
        }
    }
    return changed;
}

// ---------------------------------------------------------------- the injected source

std::string injectedSource(const Parts& parts)
{
    const userscriptheader::Header& header = *parts.header;
    const std::string_view meta = userscriptheader::block(parts.source);

    nlohmann::json info{
        {"script", {
            {"name", header.name},
            {"namespace", header.nameSpace},
            {"description", header.description},
            {"version", header.version},
            {"grant", header.grants},
            {"require", header.requireUrls},
            {"connect", header.connects},
            {"matches", header.sites},
            {"excludes", header.excludes},
            {"runAt", header.runAt},
        }},
        {"scriptMetaStr", std::string(meta)},
        {"scriptHandler", "LiteWeb"},
        {"version", "1"},
    };

    std::string out;
    out.reserve(parts.channelJs.size() + parts.gmJs.size() + parts.source.size() + 4096);
    out += headerForQt(parts.source, header);
    out += "\n;(function () {\n";
    if (ownSiteMatching(header)) out += "if (!(" + siteCheck(header) + ")) return;\n";
    out += parts.channelJs;
    out += "\n";

    std::string granted;
    for (const auto& function : functions())
        if (gmrules::granted(header, function)) granted += std::string(granted.empty() ? "" : ",") + "\"" + function.dotted + "\"";

    // The line numbers where the @require files and the script start, for error reports.
    std::string body;
    for (const auto& require : parts.requireSources) {
        body += require;
        body += "\n;\n";
    }
    const std::size_t scriptOffset = lineCount(body);
    body += parts.source;

    std::string declarations;
    for (const auto& function : functions())
        if (gmrules::granted(header, function))
            declarations += std::string("var ") + function.underscore + " = __lwApi." + function.dotted + ";\n";
    declarations += "var GM = __lwApi.GM;\nvar GM_info = __lwApi.info;\nvar unsafeWindow = window;\n";

    std::string setup = "var __lw = {file: " + nlohmann::json(std::string(parts.file)).dump()
        + ", info: " + info.dump() + ", values: " + parts.valuesJson + ", granted: [" + granted + "]";
    setup += ", requireCount: " + std::to_string(parts.requireSources.size());
    setup += ", marker: " + nlohmann::json(sourceName(parts.file)).dump();
    setup += "};\n";
    out += setup;
    out += parts.gmJs;
    out += "\n";
    out += declarations;
    // The script's first line in the whole source (1-based), so errors give the line in its file.
    const std::size_t bodyStart = lineCount(out) + 4;
    out += "__lw.bodyStart = " + std::to_string(bodyStart) + "; __lw.scriptStart = "
         + std::to_string(bodyStart + scriptOffset) + ";\n";
    out += "try {\n(function () {\n";
    out += body;
    out += "\n}).call(window);\n} catch (e) { __lwApi.report(e); }\n})();\n";
    out += "//# sourceURL=" + sourceName(parts.file) + "\n";
    return out;
}

std::string sourceName(std::string_view file)
{
    std::string name = "liteweb-userscript/";
    for (char c : file) name += (c == ' ' || c == '\n' || c == '\r') ? '_' : c;
    return name;
}

std::size_t plainScriptStart(std::string_view source, const userscriptheader::Header& header,
                             const std::vector<std::string_view>& requireSources)
{
    return lineCount(plainPrefix(source, header, requireSources)) + 1;
}

std::string plainSource(std::string_view file, std::string_view source, const userscriptheader::Header& header,
                        const std::vector<std::string_view>& requireSources)
{
    // The header stays first: Qt WebEngine reads @match etc. from it.
    std::string out = plainPrefix(source, header, requireSources);
    out += source;
    if (ownSiteMatching(header)) out += "\n}).call(window);";
    out += "\n//# sourceURL=" + sourceName(file) + "\n";
    return out;
}

} // namespace gmrules
