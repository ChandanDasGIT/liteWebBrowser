#include "oldfolders.h"

#include <filesystem>
#include <system_error>

namespace oldfolders {

bool move(const std::string& oldPath, const std::string& newPath)
{
    namespace fs = std::filesystem;
    std::error_code error;
    if (fs::exists(newPath, error) || !fs::is_directory(oldPath, error)) return false;
    fs::create_directories(fs::path(newPath).parent_path(), error);
    fs::rename(oldPath, newPath, error);
    if (error) return false;
    const fs::path oldParent = fs::path(oldPath).parent_path();
    if (fs::is_empty(oldParent, error) && !error) fs::remove(oldParent, error);
    return true;
}

} // namespace oldfolders
