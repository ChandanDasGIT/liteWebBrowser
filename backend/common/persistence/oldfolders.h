#pragma once

#include <string>

// The app was called WebBrowser before LiteWeb; its folders are moved to LiteWeb's on first start.
namespace oldfolders {

// Moves oldPath to newPath when newPath does not exist yet and oldPath does, then removes oldPath's
// parent if that left it empty. Returns true if something was moved.
bool move(const std::string& oldPath, const std::string& newPath);

} // namespace oldfolders
