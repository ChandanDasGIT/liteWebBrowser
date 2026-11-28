#include "userscriptheader.h"

namespace userscriptheader {

namespace {

std::string_view trim(std::string_view text)
{
    const auto first = text.find_first_not_of(" \t\r");
    if (first == std::string_view::npos) return {};
    const auto last = text.find_last_not_of(" \t\r");
    return text.substr(first, last - first + 1);
}

} // namespace

Header parse(std::string_view source)
{
    Header header;
    bool inside = false;
    std::size_t pos = 0;
    while (pos <= source.size()) {
        std::size_t end = source.find('\n', pos);
        if (end == std::string_view::npos) end = source.size();
        std::string_view line = trim(source.substr(pos, end - pos));
        pos = end + 1;

        if (!line.starts_with("//")) {
            if (inside || !line.empty()) {
                if (inside) break;          // the header ended without its closing line
                if (!header.present) continue;
            }
            continue;
        }
        line = trim(line.substr(2));
        if (line == "==UserScript==") {
            inside = true;
            header.present = true;
            continue;
        }
        if (line == "==/UserScript==") break;
        if (!inside || !line.starts_with("@")) continue;

        const auto split = line.find_first_of(" \t");
        const std::string_view key = line.substr(1, split == std::string_view::npos ? std::string_view::npos : split - 1);
        const std::string value(split == std::string_view::npos ? std::string_view() : trim(line.substr(split)));
        if (key == "name") header.name = value;
        else if (key == "description") header.description = value;
        else if (key == "version") header.version = value;
        else if (key == "namespace") header.nameSpace = value;
        else if (key == "grant") { if (!value.empty()) header.grants.push_back(value); }
        else if (key == "require") { if (!value.empty()) header.requireUrls.push_back(value); }
        else if (key == "connect") { if (!value.empty()) header.connects.push_back(value); }
        else if (key == "match" || key == "include") {
            if (value.empty()) continue;
            header.sites.push_back(value);
            (key == "match" ? header.matches : header.includes).push_back(value);
        }
        else if (key == "exclude") { if (!value.empty()) header.excludes.push_back(value); }
        else if (key == "run-at") header.runAt = value;
        else if (key == "noframes") header.noFrames = true;
        else if (key == "inject-into") header.separate = value == "content";
    }
    return header;
}

bool Header::usesGm() const
{
    for (const auto& grant : grants)
        if (grant != "none") return true;
    return false;
}

std::string_view block(std::string_view source)
{
    const auto start = source.find("// ==UserScript==");
    if (start == std::string_view::npos) return {};
    const auto close = source.find("// ==/UserScript==", start);
    if (close == std::string_view::npos) return {};
    const auto end = source.find('\n', close);
    return source.substr(start, (end == std::string_view::npos ? source.size() : end) - start);
}

} // namespace userscriptheader
