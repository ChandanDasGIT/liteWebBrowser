#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

// uBlock Origin's scriptlets (the code its "+js(...)" rules run in pages) for the ad blocker.
// The app carries one release of uBlock Origin's sources (dependencies/ublockScriptlets, laid out
// as uBlock's src/js/) and checks for a newer stable release every four days. A release's files
// are loaded in a hidden page (the web engine runs uBlock's modules), which hands back every
// scriptlet's details; convert() turns those into the resource list adblock-rust loads.
namespace ublockscriptlets {

inline constexpr std::string_view kBundledVersion = "1.77.4";

// The private URL scheme the hidden page loads the files from. Must be registered at start.
inline constexpr std::string_view kScheme = "liteweb-ublock";
std::string converterUrl();
// The script that reads the hidden page's result: JSON {"dump": ..., "error": ...}.
std::string resultScript();

// What the scheme serves for a URL path ("/index.html", "/resources/json-prune.js").
struct Served {
    enum class Kind { None, Page, File } kind = Kind::None;
    std::string text;               // Page: the page itself; File: the file's path under the source folder
    std::string mimeType;
};
Served serve(std::string_view urlPath);

// The hidden page's result turned into adblock-rust's resource list.
struct Converted {
    std::string resourcesJson;
    int count = 0;
    int trusted = 0;
    std::string error;
    explicit operator bool() const { return error.empty(); }
};
Converted convert(std::string_view result);

// Where the app keeps the scriptlets inside its data folder.
std::string resourcesPath(std::string_view dataFolder);
std::string downloadFolder(std::string_view dataFolder);

// Saves a converted set as the one in use. A failed conversion keeps the set in use.
struct Installed {
    std::string versionInUse;
    std::string error;
};
Installed install(const Converted& converted, std::string_view version, std::string_view versionInUse,
                  std::string_view dataFolder);

// At start: the carried release is converted (once) when there is no converted set, or when it is
// newer than the one in use (the app was updated).
bool needsBundledConversion(std::string_view versionInUse, bool haveResources);

// ---------------------------------------------------------------- updates

inline constexpr std::string_view kUserAgent = "LiteWeb";
// A check is due every four days, like the filter lists, or when asked for.
bool checkDue(bool force, long long checkedAt, long long now);
std::string latestReleaseUrl();
// The latest stable release's version, from GitHub's answer. Nothing for a beta or a bad answer.
std::optional<std::string> releaseVersion(std::string_view json);

// What follows GitHub's answer about the latest release (received: the request succeeded).
struct ReleaseCheck {
    enum class Step { Failed, UpToDate, Download } step = Step::Failed;
    std::string version;            // Download: the release to fetch
    std::string error;              // Failed: why
    bool checked = false;           // an answer came: the check counts as done
};
ReleaseCheck afterRelease(bool received, std::string_view json, std::string_view versionInUse);
// True when version (e.g. "1.78.0") is newer than inUse ("" counts as older than anything).
bool isNewer(std::string_view version, std::string_view inUse);
std::string listingUrl(std::string_view version);
// The scriptlet files ("resources/<name>.js") in GitHub's listing of src/js/resources.
std::optional<std::vector<std::string>> listedFiles(std::string_view json);
std::string fileUrl(std::string_view version, std::string_view path);

// The files of one release to download: the listed ones, then every file they import.
class Fetch {
public:
    // From GitHub's listing of src/js/resources (received: the request succeeded).
    Fetch(bool received, std::string_view listingJson);
    // The next file to download (a path under src/js), or nothing when all are here or one failed.
    std::optional<std::string> next();
    // Takes a downloaded file. False when it failed, breaks a limit or imports from outside src/js.
    bool add(std::string_view path, bool received, std::string_view body);
    const std::string& error() const noexcept { return m_error; }

private:
    std::vector<std::string> m_queue;
    std::vector<std::string> m_seen;
    size_t m_totalBytes = 0;
    std::string m_error;
};

// The relative imports of a module (resolved against its own path), in the order they appear.
// Nothing when one leaves src/js.
std::optional<std::vector<std::string>> importsOf(std::string_view path, std::string_view source);

// "Scriptlets: uBlock Origin 1.77.4 · checked 2 days ago", plus the last failed update's reason.
std::string statusText(std::string_view versionInUse, long long checkedAt, long long now, bool updating,
                       std::string_view lastError);

} // namespace ublockscriptlets
