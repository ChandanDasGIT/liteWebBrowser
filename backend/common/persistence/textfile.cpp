#include "textfile.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <system_error>

namespace textfile {

std::optional<std::string> read(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) return std::nullopt;
    std::ostringstream contents;
    contents << file.rdbuf();
    return contents.str();
}

bool writeAtomic(const std::string& path, const std::string& contents, bool ownerOnly)
{
    std::error_code error;
    const std::filesystem::path target(path);
    if (target.has_parent_path()) std::filesystem::create_directories(target.parent_path(), error);

    const std::string temporary = path + ".part";
    {
        std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
        if (!file) return false;
        if (ownerOnly) {
            std::filesystem::permissions(temporary, std::filesystem::perms::owner_read | std::filesystem::perms::owner_write,
                                         std::filesystem::perm_options::replace, error);
            if (error) return false;
        }
        file << contents;
        if (!file.flush()) return false;
    }
    std::filesystem::rename(temporary, target, error);
    return !error;
}

bool exists(const std::string& path)
{
    std::error_code error;
    return std::filesystem::exists(path, error);
}

} // namespace textfile
