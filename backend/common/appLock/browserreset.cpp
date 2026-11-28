#include "browserreset.h"

#include <algorithm>
#include <filesystem>
#include <system_error>

namespace browserreset {

std::vector<std::string> targets(const Folders& folders)
{
    namespace fs = std::filesystem;
    std::vector<std::string> list;
    const auto add = [&](const std::string& folder, const char* keep) {
        std::error_code error;
        if (folder.empty() || !fs::is_directory(folder, error)) return;
        std::vector<std::string> entries;
        for (const auto& entry : fs::directory_iterator(folder, error)) {
            if (keep && entry.path().filename() == keep) continue;
            entries.push_back(entry.path().string());
        }
        std::sort(entries.begin(), entries.end());
        list.insert(list.end(), entries.begin(), entries.end());
    };
    add(folders.config, nullptr);
    add(folders.data, kKeptInData);
    add(folders.cache, nullptr);
    return list;
}

bool run(const Folders& folders)
{
    bool all = true;
    for (const std::string& path : targets(folders)) {
        std::error_code error;
        std::filesystem::remove_all(path, error);
        if (error) all = false;
    }
    return all;
}

} // namespace browserreset
