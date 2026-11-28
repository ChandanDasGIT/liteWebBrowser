#pragma once

#include <string>
#include <string_view>

// Text written into a JavaScript source as a string literal: "a\"b\n" for a"b<newline>.
// Used by the scripts that lite mode, the ad blocker and the mpv button run in pages.
namespace jsstring {

std::string quote(std::string_view text);

} // namespace jsstring
