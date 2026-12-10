#pragma once

#include <optional>
#include <string>

// Whole-file reads and writes for settings, the session and filter lists.
namespace textfile {

std::optional<std::string> read(const std::string& path);

// Writes next to the file and renames over it, so a crash never leaves half a file.
// Creates missing folders. ownerOnly makes the file readable and writable by the user only.
bool writeAtomic(const std::string& path, const std::string& contents, bool ownerOnly = false);

bool exists(const std::string& path);

} // namespace textfile
