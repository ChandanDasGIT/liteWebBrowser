#pragma once

#include <string>
#include <string_view>
#include <vector>

// A user script's "// ==UserScript==" ... "// ==/UserScript==" header. Qt WebEngine reads @match,
// @include, @exclude and @run-at itself when the script is installed; this reads them (and the rest)
// for the Scripts tab, plus what Qt does not: @noframes and @inject-into.
namespace userscriptheader {

struct Header {
    bool present = false;               // the source has a header at all
    std::string name;
    std::string description;
    std::string version;
    std::string nameSpace;              // @namespace
    std::vector<std::string> grants;    // @grant: the GM functions it uses ("none": none)
    std::vector<std::string> requireUrls; // @require: script files run before it
    std::vector<std::string> connects;  // @connect: hosts GM.xmlHttpRequest may reach
    std::vector<std::string> sites;     // @match and @include
    std::vector<std::string> matches;   // @match
    std::vector<std::string> includes;  // @include
    std::vector<std::string> excludes;  // @exclude
    std::string runAt;                  // "document-start", "document-end", "document-idle" or ""
    bool noFrames = false;              // @noframes: top pages only
    bool separate = false;              // @inject-into content: away from the page's own scripts

    // Whether it asks for any GM function (then it runs away from the page, with them).
    bool usesGm() const;
};

Header parse(std::string_view source);

// The header itself, from "// ==UserScript==" to "// ==/UserScript==" (empty without one).
std::string_view block(std::string_view source);

} // namespace userscriptheader
