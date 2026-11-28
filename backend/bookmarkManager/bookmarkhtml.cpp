#include "bookmarkhtml.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <vector>

namespace {

std::string escape(std::string_view text)
{
    std::string out;
    for (char c : text) {
        switch (c) {
        case '&': out += "&amp;"; break;
        case '<': out += "&lt;"; break;
        case '>': out += "&gt;"; break;
        case '"': out += "&quot;"; break;
        default: out += c;
        }
    }
    return out;
}

void appendUtf8(std::string& out, std::uint32_t code)
{
    if (code < 0x80) {
        out += char(code);
    } else if (code < 0x800) {
        out += char(0xC0 | (code >> 6));
        out += char(0x80 | (code & 0x3F));
    } else if (code < 0x10000) {
        out += char(0xE0 | (code >> 12));
        out += char(0x80 | ((code >> 6) & 0x3F));
        out += char(0x80 | (code & 0x3F));
    } else if (code < 0x110000) {
        out += char(0xF0 | (code >> 18));
        out += char(0x80 | ((code >> 12) & 0x3F));
        out += char(0x80 | ((code >> 6) & 0x3F));
        out += char(0x80 | (code & 0x3F));
    }
}

std::string unescape(std::string_view text)
{
    std::string out;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] != '&') {
            out += text[i];
            continue;
        }
        const std::size_t end = text.find(';', i);
        if (end == std::string_view::npos || end - i > 10) {
            out += '&';
            continue;
        }
        const std::string_view name = text.substr(i + 1, end - i - 1);
        if (name == "amp") out += '&';
        else if (name == "lt") out += '<';
        else if (name == "gt") out += '>';
        else if (name == "quot") out += '"';
        else if (name == "apos" || name == "#39") out += '\'';
        else if (name == "nbsp") out += ' ';
        else if (name.size() > 1 && name[0] == '#') {
            std::uint32_t code = 0;
            bool ok = true;
            const bool hex = name[1] == 'x' || name[1] == 'X';
            for (std::size_t k = hex ? 2 : 1; k < name.size(); ++k) {
                const char c = name[k];
                if (std::isdigit(static_cast<unsigned char>(c))) code = code * (hex ? 16 : 10) + std::uint32_t(c - '0');
                else if (hex && std::isxdigit(static_cast<unsigned char>(c)))
                    code = code * 16 + std::uint32_t(std::tolower(static_cast<unsigned char>(c)) - 'a' + 10);
                else ok = false;
                if (code > 0x10FFFF) ok = false;
            }
            if (!ok) {
                out += '&';
                continue;
            }
            appendUtf8(out, code);
        } else {
            out += '&';
            continue;
        }
        i = end;
    }
    return out;
}

void writeNode(std::string& out, const BookmarkStore::Node& node, int depth)
{
    const std::string indent(std::size_t(depth) * 4, ' ');
    for (const auto& child : node.children) {
        if (child.folder) {
            // Other browsers put the folder marked this way on their own bookmarks bar.
            const std::string barMark = child.bar ? " PERSONAL_TOOLBAR_FOLDER=\"true\"" : "";
            out += indent + "<DT><H3 ADD_DATE=\"" + std::to_string(child.added) + "\"" + barMark + ">" + escape(child.title) + "</H3>\n";
            out += indent + "<DL><p>\n";
            writeNode(out, child, depth + 1);
            out += indent + "</DL><p>\n";
        } else {
            out += indent + "<DT><A HREF=\"" + escape(child.url) + "\" ADD_DATE=\"" + std::to_string(child.added) + "\">"
                + escape(child.title) + "</A>\n";
        }
    }
}

// ---- reading: a small tag scanner, enough for what browsers write ----

struct Tag {
    std::string name;            // upper case, "/A" for a closing tag
    std::string_view attributes;
};

std::string upper(std::string_view text)
{
    std::string out(text);
    for (char& c : out) c = char(std::toupper(static_cast<unsigned char>(c)));
    return out;
}

// The value of NAME="..." (or '...', or unquoted) in a tag's attributes, empty if missing.
std::string attribute(std::string_view attributes, std::string_view name)
{
    const std::string upperAttributes = upper(attributes);
    const std::string key = upper(name);
    std::size_t pos = 0;
    while ((pos = upperAttributes.find(key, pos)) != std::string::npos) {
        const bool startOk = pos == 0 || std::isspace(static_cast<unsigned char>(upperAttributes[pos - 1]));
        std::size_t p = pos + key.size();
        while (p < attributes.size() && std::isspace(static_cast<unsigned char>(attributes[p]))) ++p;
        if (!startOk || p >= attributes.size() || attributes[p] != '=') {
            pos += key.size();
            continue;
        }
        ++p;
        while (p < attributes.size() && std::isspace(static_cast<unsigned char>(attributes[p]))) ++p;
        if (p >= attributes.size()) return {};
        if (attributes[p] == '"' || attributes[p] == '\'') {
            const char quote = attributes[p];
            const std::size_t end = attributes.find(quote, p + 1);
            return unescape(attributes.substr(p + 1, end == std::string_view::npos ? std::string_view::npos : end - p - 1));
        }
        std::size_t end = p;
        while (end < attributes.size() && !std::isspace(static_cast<unsigned char>(attributes[end]))) ++end;
        return unescape(attributes.substr(p, end - p));
    }
    return {};
}

long long number(const std::string& text)
{
    long long value = 0;
    for (char c : text) {
        if (!std::isdigit(static_cast<unsigned char>(c))) return 0;
        if (value > 100000000000000000LL) return 0;
        value = value * 10 + (c - '0');
    }
    // Some browsers write microseconds.
    while (value > 100000000000LL) value /= 1000;
    return value;
}

std::string trimmed(std::string text)
{
    const auto notSpace = [](unsigned char c) { return !std::isspace(c); };
    text.erase(text.begin(), std::find_if(text.begin(), text.end(), notSpace));
    text.erase(std::find_if(text.rbegin(), text.rend(), notSpace).base(), text.end());
    return text;
}

} // namespace

namespace bookmarkhtml {

std::string write(const BookmarkStore::Node& root)
{
    std::string out =
        "<!DOCTYPE NETSCAPE-Bookmark-file-1>\n"
        "<META HTTP-EQUIV=\"Content-Type\" CONTENT=\"text/html; charset=UTF-8\">\n"
        "<TITLE>Bookmarks</TITLE>\n"
        "<H1>Bookmarks</H1>\n"
        "<DL><p>\n";
    writeNode(out, root, 1);
    out += "</DL><p>\n";
    return out;
}

std::optional<BookmarkStore::Node> read(std::string_view html)
{
    BookmarkStore::Node root;
    root.folder = true;
    // The open folders. A folder's <H3> names the next <DL>, which holds its contents.
    std::vector<BookmarkStore::Node*> stack{&root};
    std::optional<BookmarkStore::Node> pendingFolder;
    int depthOfFirstList = -1;
    int listDepth = 0;
    int bookmarks = 0;

    std::size_t pos = 0;
    while (pos < html.size()) {
        const std::size_t open = html.find('<', pos);
        if (open == std::string_view::npos) break;
        if (html.substr(open, 4) == "<!--") {
            const std::size_t end = html.find("-->", open + 4);
            pos = end == std::string_view::npos ? html.size() : end + 3;
            continue;
        }
        const std::size_t close = html.find('>', open + 1);
        if (close == std::string_view::npos) break;
        const std::string_view inside = html.substr(open + 1, close - open - 1);
        std::size_t nameEnd = 0;
        while (nameEnd < inside.size() && !std::isspace(static_cast<unsigned char>(inside[nameEnd]))) ++nameEnd;
        const std::string name = upper(inside.substr(0, nameEnd));
        const std::string_view attributes = inside.substr(nameEnd);
        pos = close + 1;

        if (name == "A" || name == "H3") {
            const std::string closing = "</" + name;
            std::size_t end = pos;
            // The text runs to the closing tag (any case).
            while (end < html.size()) {
                end = html.find("</", end);
                if (end == std::string_view::npos) break;
                if (upper(html.substr(end, closing.size())) == closing) break;
                end += 2;
            }
            if (end == std::string_view::npos) end = html.size();
            const std::string text = trimmed(unescape(html.substr(pos, end - pos)));
            pos = end;

            if (name == "A") {
                std::string url = attribute(attributes, "HREF");
                // Firefox's "place:" links only mean something inside Firefox.
                if (url.empty() || url.starts_with("place:")) continue;
                BookmarkStore::Node bookmark;
                bookmark.url = std::move(url);
                bookmark.title = text.empty() ? bookmark.url : text;
                bookmark.added = number(attribute(attributes, "ADD_DATE"));
                stack.back()->children.push_back(std::move(bookmark));
                ++bookmarks;
            } else {
                BookmarkStore::Node folder;
                folder.folder = true;
                folder.title = text.empty() ? "Folder" : text;
                folder.added = number(attribute(attributes, "ADD_DATE"));
                // The other browser's bookmarks bar.
                folder.bar = upper(attribute(attributes, "PERSONAL_TOOLBAR_FOLDER")) == "TRUE";
                pendingFolder = std::move(folder);
            }
        } else if (name == "DL") {
            ++listDepth;
            if (depthOfFirstList < 0) {
                depthOfFirstList = listDepth;      // the outermost list is the file itself
                continue;
            }
            BookmarkStore::Node folder;
            if (pendingFolder) folder = std::move(*pendingFolder);
            else { folder.folder = true; folder.title = "Folder"; }
            pendingFolder.reset();
            stack.back()->children.push_back(std::move(folder));
            stack.push_back(&stack.back()->children.back());
        } else if (name == "/DL") {
            if (listDepth > depthOfFirstList && stack.size() > 1) stack.pop_back();
            if (listDepth > 0) --listDepth;
        }
    }
    if (bookmarks == 0) return std::nullopt;
    return root;
}

} // namespace bookmarkhtml
