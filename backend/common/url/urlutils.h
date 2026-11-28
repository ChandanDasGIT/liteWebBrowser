#pragma once

#include <string>
#include <string_view>

// Small URL helpers shared by the url bar, the tab bar and (later) the ad blocker and mpv launcher.
// Plain string work: no parsing library, no network.
namespace urlutils {

std::string trim(std::string_view text);

// "https://x", "file:///x", "about:blank", "view-source:..." have a scheme;
// "localhost:8080" and "example.com" do not.
bool hasScheme(std::string_view text);

// True for "example.com", "sub.example.co.uk/path", "localhost:3000", "192.168.1.1".
bool looksLikeHost(std::string_view text);

// Percent-encodes everything except unreserved characters (RFC 3986); spaces become "+".
std::string encodeQuery(std::string_view text);

// "https://www.example.com:8080/a?b" -> "example.com". Empty if there is no host.
std::string hostOf(std::string_view url);

// "https://example.com/a/b?c#d" -> "/a/b?c#d". "/" if there is no path.
std::string pathOf(std::string_view url);

} // namespace urlutils
