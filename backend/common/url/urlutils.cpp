#include "urlutils.h"

#include <array>
#include <cctype>

namespace urlutils {

namespace {

bool isSpace(char c) { return std::isspace(static_cast<unsigned char>(c)) != 0; }
bool isAlpha(char c) { return std::isalpha(static_cast<unsigned char>(c)) != 0; }
bool isDigit(char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; }
bool isAlnum(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; }

std::string lower(std::string_view text)
{
    std::string out(text);
    for (auto& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

// Schemes that are written without "//" after the colon.
constexpr std::array<std::string_view, 6> kOpaqueSchemes{
    "about", "data", "view-source", "mailto", "javascript", "blob"};

// The host part of an input without scheme: up to the first '/', '?' or '#'.
std::string_view hostPart(std::string_view text)
{
    const auto end = text.find_first_of("/?#");
    return end == std::string_view::npos ? text : text.substr(0, end);
}

bool isIpv4(std::string_view host)
{
    int dots = 0;
    int digits = 0;
    for (char c : host) {
        if (c == '.') {
            if (digits == 0) return false;
            ++dots;
            digits = 0;
        } else if (isDigit(c)) {
            if (++digits > 3) return false;
        } else {
            return false;
        }
    }
    return dots == 3 && digits > 0;
}

} // namespace

std::string trim(std::string_view text)
{
    std::size_t begin = 0;
    std::size_t end = text.size();
    while (begin < end && isSpace(text[begin])) ++begin;
    while (end > begin && isSpace(text[end - 1])) --end;
    return std::string(text.substr(begin, end - begin));
}

bool hasScheme(std::string_view text)
{
    const auto colon = text.find(':');
    if (colon == std::string_view::npos || colon == 0) return false;

    const std::string_view scheme = text.substr(0, colon);
    if (!isAlpha(scheme.front())) return false;
    for (char c : scheme)
        if (!isAlnum(c) && c != '+' && c != '-' && c != '.') return false;

    if (text.substr(colon + 1).starts_with("//")) return true;
    const std::string name = lower(scheme);
    for (auto opaque : kOpaqueSchemes)
        if (name == opaque) return true;
    return false;
}

bool looksLikeHost(std::string_view text)
{
    if (text.empty()) return false;
    for (char c : text)
        if (isSpace(c)) return false;

    std::string_view host = hostPart(text);
    if (const auto colon = host.rfind(':'); colon != std::string_view::npos) {
        const std::string_view port = host.substr(colon + 1);
        if (port.empty()) return false;
        for (char c : port)
            if (!isDigit(c)) return false;
        host = host.substr(0, colon);
    }
    if (host.empty()) return false;
    if (lower(host) == "localhost" || isIpv4(host)) return true;

    // name.tld: no empty labels, letters/digits/hyphens only, the last label two or more letters.
    const auto lastDot = host.rfind('.');
    if (lastDot == std::string_view::npos || lastDot == 0 || lastDot + 1 >= host.size()) return false;
    char previous = '.';
    for (char c : host) {
        if (c == '.') {
            if (previous == '.') return false;
        } else if (!isAlnum(c) && c != '-') {
            return false;
        }
        previous = c;
    }
    const std::string_view tld = host.substr(lastDot + 1);
    if (tld.size() < 2) return false;
    for (char c : tld)
        if (!isAlpha(c)) return false;
    return true;
}

std::string encodeQuery(std::string_view text)
{
    static constexpr char kHex[] = "0123456789ABCDEF";
    std::string out;
    out.reserve(text.size() * 3);
    for (char c : text) {
        const auto byte = static_cast<unsigned char>(c);
        if (isAlnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            out += c;
        } else if (c == ' ') {
            out += '+';
        } else {
            out += '%';
            out += kHex[byte >> 4];
            out += kHex[byte & 0x0F];
        }
    }
    return out;
}

std::string hostOf(std::string_view url)
{
    const auto schemeEnd = url.find("://");
    if (schemeEnd == std::string_view::npos) return {};
    std::string_view rest = url.substr(schemeEnd + 3);

    std::string_view host = hostPart(rest);
    if (const auto at = host.rfind('@'); at != std::string_view::npos) host = host.substr(at + 1);
    if (const auto colon = host.rfind(':'); colon != std::string_view::npos) host = host.substr(0, colon);

    std::string out = lower(host);
    if (out.starts_with("www.")) out.erase(0, 4);
    return out;
}

std::string pathOf(std::string_view url)
{
    const auto schemeEnd = url.find("://");
    if (schemeEnd == std::string_view::npos) return "/";
    const std::string_view rest = url.substr(schemeEnd + 3);
    const auto start = rest.find_first_of("/?#");
    if (start == std::string_view::npos) return "/";
    std::string path(rest.substr(start));
    if (path.front() != '/') path.insert(path.begin(), '/');
    return path;
}

} // namespace urlutils
