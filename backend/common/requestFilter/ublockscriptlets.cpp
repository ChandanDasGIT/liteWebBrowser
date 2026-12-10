#include "ublockscriptlets.h"

#include "common/persistence/textfile.h"
#include "topBar/appSettings/adblocksettings.h"

#include <algorithm>
#include <nlohmann/json.hpp>

namespace ublockscriptlets {

namespace {

constexpr std::string_view kRepo = "gorhill/uBlock";
constexpr size_t kMaxFiles = 200;
constexpr size_t kMaxFileBytes = 1u << 20;
constexpr size_t kMaxTotalBytes = 8u << 20;
// Permission bit adblock-rust checks against the lists' trust (AdblockEngine::List::trusted).
constexpr int kTrustedBit = 1;

// The hidden page: loads uBlock's scriptlet modules and leaves each scriptlet's details behind.
constexpr std::string_view kPage = R"(<!DOCTYPE html>
<meta charset="utf-8">
<script>
window.addEventListener('error', e => { window.__liteError = String(e.message || 'a scriptlet file failed'); });
</script>
<script type="module" onerror="window.__liteError = 'a scriptlet file could not be loaded'">
import { builtinScriptlets } from './resources/scriptlets.js';
const nameOf = d => typeof d === 'function' ? (d.details && d.details.name) || '' : d;
window.__liteDump = JSON.stringify(builtinScriptlets.map(e => ({
    name: e.name,
    aliases: Array.isArray(e.aliases) ? e.aliases : [],
    dependencies: Array.isArray(e.dependencies) ? e.dependencies.map(nameOf) : [],
    requiresTrust: e.requiresTrust === true,
    functionName: typeof e.fn === 'function' ? e.fn.name : '',
    source: typeof e.fn === 'function' ? e.fn.toString() : '',
})));
</script>
)";

std::string base64(std::string_view data)
{
    static constexpr char kDigits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve((data.size() + 2) / 3 * 4);
    size_t i = 0;
    for (; i + 2 < data.size(); i += 3) {
        const unsigned n = (unsigned char)data[i] << 16 | (unsigned char)data[i + 1] << 8 | (unsigned char)data[i + 2];
        out += kDigits[n >> 18 & 63];
        out += kDigits[n >> 12 & 63];
        out += kDigits[n >> 6 & 63];
        out += kDigits[n & 63];
    }
    if (i < data.size()) {
        const unsigned n = (unsigned char)data[i] << 16 | (i + 1 < data.size() ? (unsigned char)data[i + 1] << 8 : 0u);
        out += kDigits[n >> 18 & 63];
        out += kDigits[n >> 12 & 63];
        out += i + 1 < data.size() ? kDigits[n >> 6 & 63] : '=';
        out += '=';
    }
    return out;
}

bool safeSegment(std::string_view segment)
{
    if (segment.empty() || segment.front() == '.') return false;
    return std::all_of(segment.begin(), segment.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.';
    });
}

std::vector<std::string_view> segments(std::string_view path)
{
    std::vector<std::string_view> out;
    size_t start = 0;
    while (start <= path.size()) {
        const size_t slash = path.find('/', start);
        const size_t end = slash == std::string_view::npos ? path.size() : slash;
        out.push_back(path.substr(start, end - start));
        if (slash == std::string_view::npos) break;
        start = slash + 1;
    }
    return out;
}

// A file path under src/js: safe names only, a .js file.
bool safePath(std::string_view path)
{
    if (!path.ends_with(".js")) return false;
    const auto parts = segments(path);
    return std::all_of(parts.begin(), parts.end(), safeSegment);
}

std::optional<std::vector<long>> versionParts(std::string_view version)
{
    std::vector<long> parts;
    size_t start = 0;
    while (start <= version.size()) {
        size_t dot = version.find('.', start);
        if (dot == std::string_view::npos) dot = version.size();
        const std::string_view digits = version.substr(start, dot - start);
        if (digits.empty() || digits.size() > 6 || !std::all_of(digits.begin(), digits.end(), [](char c) { return c >= '0' && c <= '9'; }))
            return std::nullopt;
        parts.push_back(std::stol(std::string(digits)));
        start = dot + 1;
        if (dot == version.size()) break;
    }
    if (parts.size() < 2 || parts.size() > 4) return std::nullopt;
    return parts;
}

std::string ago(long long seconds)
{
    auto unit = [](long long count, const char* name) {
        return std::to_string(count) + " " + name + (count == 1 ? "" : "s") + " ago";
    };
    if (seconds < 60) return "just now";
    if (seconds < 3600) return unit(seconds / 60, "minute");
    if (seconds < 86400) return unit(seconds / 3600, "hour");
    return unit(seconds / 86400, "day");
}

} // namespace

std::string converterUrl()
{
    return std::string(kScheme) + "://scriptlets/index.html";
}

std::string resultScript()
{
    return "JSON.stringify({dump: window.__liteDump || null, error: window.__liteError || null})";
}

Served serve(std::string_view urlPath)
{
    if (urlPath == "/" || urlPath == "/index.html") return {Served::Kind::Page, std::string(kPage), "text/html"};
    if (!urlPath.starts_with('/') || !safePath(urlPath.substr(1))) return {};
    return {Served::Kind::File, std::string(urlPath.substr(1)), "text/javascript"};
}

Converted convert(std::string_view result)
{
    Converted out;
    const nlohmann::json parsed = nlohmann::json::parse(result, nullptr, false);
    if (!parsed.is_object() || !parsed.contains("dump") || !parsed["dump"].is_string()) {
        out.error = "the scriptlets did not load";
        if (parsed.is_object() && parsed.contains("error") && parsed["error"].is_string())
            out.error += " (" + parsed["error"].get<std::string>() + ")";
        return out;
    }
    const nlohmann::json entries = nlohmann::json::parse(parsed["dump"].get<std::string>(), nullptr, false);
    if (!entries.is_array() || entries.empty()) {
        out.error = "the scriptlet list was empty";
        return out;
    }

    std::vector<std::string> names;
    nlohmann::json resources = nlohmann::json::array();
    try {
        for (const auto& entry : entries) {
            const std::string name = entry.at("name").get<std::string>();
            const std::string functionName = entry.at("functionName").get<std::string>();
            const std::string source = entry.at("source").get<std::string>();
            const auto aliases = entry.at("aliases").get<std::vector<std::string>>();
            // adblock-rust calls a scriptlet by the name of the function its source starts with.
            // Helpers (some are classes) are put in the page as they are.
            const bool scriptlet = name.ends_with(".js");
            if (name.empty() || source.empty()
                || (scriptlet && (functionName.empty() || !source.starts_with("function " + functionName + "(")))) {
                out.error = name + " has no named function";
                return out;
            }
            for (const std::string& id : aliases) names.push_back(id);
            names.push_back(name);
            const bool trusted = entry.at("requiresTrust").get<bool>();
            resources.push_back({
                {"name", name},
                {"aliases", aliases},
                // Scriptlets named by +js rules ("x.js"); helpers ("x.fn") only come in as dependencies.
                {"kind", {{"mime", scriptlet ? "application/javascript" : "fn/javascript"}}},
                {"content", base64(source)},
                {"dependencies", entry.at("dependencies").get<std::vector<std::string>>()},
                {"permission", trusted ? kTrustedBit : 0},
            });
            out.trusted += trusted ? 1 : 0;
        }
    } catch (const nlohmann::json::exception&) {
        out.error = "a scriptlet's details were incomplete";
        return out;
    }

    std::vector<std::string> sorted = names;
    std::sort(sorted.begin(), sorted.end());
    if (const auto twice = std::adjacent_find(sorted.begin(), sorted.end()); twice != sorted.end()) {
        out.error = *twice + " is listed twice";
        return out;
    }
    for (const auto& resource : resources) {
        for (const auto& dependency : resource["dependencies"]) {
            if (!std::binary_search(sorted.begin(), sorted.end(), dependency.get<std::string>())) {
                out.error = resource["name"].get<std::string>() + " needs the missing " + dependency.get<std::string>();
                return out;
            }
        }
    }
    out.count = int(resources.size());
    out.resourcesJson = resources.dump();
    return out;
}

std::string resourcesPath(std::string_view dataFolder)
{
    return std::string(dataFolder) + "/scriptlets/resources.json";
}

std::string downloadFolder(std::string_view dataFolder)
{
    return std::string(dataFolder) + "/scriptlets/download";
}

Installed install(const Converted& converted, std::string_view version, std::string_view versionInUse,
                  std::string_view dataFolder)
{
    if (!converted) return {std::string(versionInUse), converted.error};
    if (!textfile::writeAtomic(resourcesPath(dataFolder), converted.resourcesJson))
        return {std::string(versionInUse), "the scriptlets could not be saved"};
    return {std::string(version), {}};
}

bool needsBundledConversion(std::string_view versionInUse, bool haveResources)
{
    return !haveResources || versionInUse.empty() || isNewer(kBundledVersion, versionInUse);
}

bool checkDue(bool force, long long checkedAt, long long now)
{
    return force || AdblockSettings::isStale(checkedAt, now);
}

std::string latestReleaseUrl()
{
    return "https://api.github.com/repos/" + std::string(kRepo) + "/releases/latest";
}

std::optional<std::string> releaseVersion(std::string_view json)
{
    const nlohmann::json release = nlohmann::json::parse(json, nullptr, false);
    if (!release.is_object()) return std::nullopt;
    if (release.value("prerelease", true) || release.value("draft", true)) return std::nullopt;
    const auto tag = release.find("tag_name");
    if (tag == release.end() || !tag->is_string()) return std::nullopt;
    const std::string version = tag->get<std::string>();
    if (!versionParts(version)) return std::nullopt;            // betas ("1.77.5b9") are left out
    return version;
}

ReleaseCheck afterRelease(bool received, std::string_view json, std::string_view versionInUse)
{
    ReleaseCheck out;
    if (!received) {
        out.error = "GitHub could not be reached";
        return out;
    }
    const auto version = releaseVersion(json);
    if (!version) {
        out.error = "GitHub's answer could not be read";
        return out;
    }
    out.checked = true;
    out.step = isNewer(*version, versionInUse) ? ReleaseCheck::Step::Download : ReleaseCheck::Step::UpToDate;
    out.version = *version;
    return out;
}

bool isNewer(std::string_view version, std::string_view inUse)
{
    const auto parts = versionParts(version);
    if (!parts) return false;
    const auto current = versionParts(inUse);
    if (!current) return true;
    return *parts > *current;
}

std::string listingUrl(std::string_view version)
{
    return "https://api.github.com/repos/" + std::string(kRepo) + "/contents/src/js/resources?ref=" + std::string(version);
}

std::optional<std::vector<std::string>> listedFiles(std::string_view json)
{
    const nlohmann::json listing = nlohmann::json::parse(json, nullptr, false);
    if (!listing.is_array()) return std::nullopt;
    std::vector<std::string> files;
    bool haveEntry = false;
    for (const auto& item : listing) {
        if (!item.is_object() || item.value("type", "") != "file") continue;
        const std::string name = item.value("name", "");
        if (!name.ends_with(".js")) continue;
        if (!safeSegment(name)) return std::nullopt;
        haveEntry = haveEntry || name == "scriptlets.js";
        files.push_back("resources/" + name);
    }
    if (!haveEntry) return std::nullopt;                       // the page starts from scriptlets.js
    return files;
}

std::string fileUrl(std::string_view version, std::string_view path)
{
    return "https://raw.githubusercontent.com/" + std::string(kRepo) + "/" + std::string(version) + "/src/js/" + std::string(path);
}

Fetch::Fetch(bool received, std::string_view listingJson)
{
    const auto files = received ? listedFiles(listingJson) : std::nullopt;
    if (!files) {
        m_error = "the release's file list could not be read";
        return;
    }
    m_queue = *files;
}

std::optional<std::string> Fetch::next()
{
    if (!m_error.empty() || m_queue.empty()) return std::nullopt;
    std::string path = m_queue.front();
    m_queue.erase(m_queue.begin());
    m_seen.push_back(path);
    return path;
}

bool Fetch::add(std::string_view path, bool received, std::string_view body)
{
    if (!received) {
        m_error = std::string(path) + " could not be downloaded";
        return false;
    }
    m_totalBytes += body.size();
    if (body.empty() || body.size() > kMaxFileBytes || m_totalBytes > kMaxTotalBytes) {
        m_error = std::string(path) + " is empty or too large";
        return false;
    }
    const auto imports = importsOf(path, body);
    if (!imports) {
        m_error = std::string(path) + " imports a file from outside src/js";
        return false;
    }
    for (const std::string& file : *imports) {
        const bool known = std::find(m_seen.begin(), m_seen.end(), file) != m_seen.end()
            || std::find(m_queue.begin(), m_queue.end(), file) != m_queue.end();
        if (!known) m_queue.push_back(file);
    }
    if (m_seen.size() + m_queue.size() > kMaxFiles) {
        m_error = "the release has too many scriptlet files";
        return false;
    }
    return true;
}

std::optional<std::vector<std::string>> importsOf(std::string_view path, std::string_view source)
{
    std::vector<std::string> out;
    size_t lineStart = 0;
    while (lineStart < source.size()) {
        const std::string_view rest = source.substr(lineStart);
        // Module imports sit at the start of a line: "import ... from '...';", "import '...';",
        // "export { ... } from '...';" and "export * from '...';".
        if (rest.starts_with("import ") || rest.starts_with("import{") || rest.starts_with("import'")
            || rest.starts_with("export {") || rest.starts_with("export *")) {
            const size_t end = rest.find(';');
            const std::string_view statement = rest.substr(0, end);
            const bool isExport = rest.starts_with("export");
            if (!isExport || statement.find(" from ") != std::string_view::npos) {
                const size_t close = statement.find_last_of("'\"");
                const size_t open = close == std::string_view::npos ? close : statement.find_last_of(statement[close], close - 1);
                if (close != std::string_view::npos && open != std::string_view::npos) {
                    const std::string_view specifier = statement.substr(open + 1, close - open - 1);
                    if (!specifier.starts_with("./") && !specifier.starts_with("../")) return std::nullopt;
                    std::vector<std::string_view> resolved = segments(path);
                    resolved.pop_back();                          // the module's own folder
                    for (std::string_view part : segments(specifier)) {
                        if (part == ".") continue;
                        if (part == "..") {
                            if (resolved.empty()) return std::nullopt;
                            resolved.pop_back();
                        } else {
                            resolved.push_back(part);
                        }
                    }
                    std::string file;
                    for (std::string_view part : resolved) file += (file.empty() ? "" : "/") + std::string(part);
                    if (!safePath(file)) return std::nullopt;
                    if (std::find(out.begin(), out.end(), file) == out.end()) out.push_back(file);
                }
            }
        }
        const size_t newline = source.find('\n', lineStart);
        if (newline == std::string_view::npos) break;
        lineStart = newline + 1;
    }
    return out;
}

std::string statusText(std::string_view versionInUse, long long checkedAt, long long now, bool updating,
                       std::string_view lastError)
{
    std::string text = versionInUse.empty() ? std::string("Scriptlets: not loaded")
                                            : "Scriptlets: uBlock Origin " + std::string(versionInUse);
    if (updating) return text + " · checking for an update…";
    text += checkedAt <= 0 ? std::string(" · not checked for updates yet")
                           : " · checked " + ago(now > checkedAt ? now - checkedAt : 0);
    if (!lastError.empty()) text += " · last update failed: " + std::string(lastError);
    return text;
}

} // namespace ublockscriptlets
