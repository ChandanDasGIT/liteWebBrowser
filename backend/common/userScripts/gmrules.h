#pragma once

#include "common/userScripts/userscriptheader.h"

#include <map>
#include <string>
#include <string_view>
#include <vector>

// The Greasemonkey side of user scripts: which GM functions a script gets, which hosts its
// requests may reach, where its @require files are kept, its stored values, and the source that is
// injected (the script wrapped with the GM functions).
namespace gmrules {

// The GM functions LiteWeb has, as {GM_name, GM.name}. A @grant of either name gives both.
struct Function {
    const char* underscore;
    const char* dotted;
};
const std::vector<Function>& functions();
bool granted(const userscriptheader::Header& header, const Function& function);

// Whether a request from a script on pageHost may go to host: the page's own site, or a @connect
// entry ("*" any, "self" the page's site, else that host and its subdomains).
bool hostAllowed(const userscriptheader::Header& header, std::string_view host, std::string_view pageHost);

// Where a script runs. Qt WebEngine runs a script only where @match AND @include both fit, and
// reads no /regular expressions/; Greasemonkey runs it where either fits. A script with @include
// lines or a /regex/ @exclude is matched by LiteWeb itself (the header Qt sees loses its site
// lines, and the source starts with siteCheck).
bool ownSiteMatching(const userscriptheader::Header& header);
// A JavaScript expression: whether location.href is one of the script's sites.
std::string siteCheck(const userscriptheader::Header& header);
// The header as Qt WebEngine gets it (without its site lines when LiteWeb matches them itself).
std::string headerForQt(std::string_view source, const userscriptheader::Header& header);
// A JavaScript regular expression source for a @match pattern, or for an @include / @exclude
// (a glob with * or a /regular expression/). Empty when the pattern cannot be read.
std::string matchRegex(std::string_view pattern);
std::string includeRegex(std::string_view pattern);

// The file name a @require URL is kept under (the same URL always gives the same name).
std::string requireFileName(std::string_view url);

// Each script's stored values (GM_setValue): {script file: {key: JSON value}}.
class Values {
public:
    bool load(const std::string& path);
    bool save(const std::string& path) const;
    // A script's values as a JSON object text ("{}" when it has none).
    std::string of(std::string_view file) const;
    // valueJson: the value as JSON text; false if it is not valid JSON.
    bool set(std::string_view file, std::string_view key, std::string_view valueJson);
    bool remove(std::string_view file, std::string_view key);
    // Drops the values of scripts that no longer exist.
    bool keepOnly(const std::vector<std::string>& files);

private:
    std::map<std::string, std::map<std::string, std::string>, std::less<>> m_values;
};

// The name a script's source carries (//# sourceURL), so its errors name the script.
std::string sourceName(std::string_view file);

// A script without GM functions: its @require files and itself, named for its errors.
// When LiteWeb matches its sites itself, it is wrapped in a function (as in other script managers).
std::string plainSource(std::string_view file, std::string_view source, const userscriptheader::Header& header,
                        const std::vector<std::string_view>& requireSources);
// The line (1-based) of plainSource's result where the script itself starts.
std::size_t plainScriptStart(std::string_view source, const userscriptheader::Header& header,
                             const std::vector<std::string_view>& requireSources);

// Everything put together for one script.
struct Parts {
    std::string_view file;
    std::string_view source;
    const userscriptheader::Header* header = nullptr;
    std::vector<std::string_view> requireSources; // the @require files' sources, in order
    std::string_view channelJs;                 // Qt's qwebchannel.js
    std::string_view gmJs;                      // LiteWeb's GM functions
    std::string valuesJson = "{}";
};
// The header first (Qt WebEngine reads @match etc. from it), then one function holding the GM
// functions, the @require files and the script. Errors are reported with the script's own line.
std::string injectedSource(const Parts& parts);

} // namespace gmrules
