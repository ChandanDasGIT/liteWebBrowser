#include "mpvbutton.h"

#include "common/url/urlutils.h"

#include <array>
#include <cstdlib>
#include <spawn.h>
#include <sstream>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include <vector>

extern char** environ;

namespace {

bool startsWithAny(std::string_view text, std::initializer_list<std::string_view> prefixes)
{
    for (auto prefix : prefixes)
        if (text.starts_with(prefix)) return true;
    return false;
}

bool endsWithAny(std::string_view text, std::initializer_list<std::string_view> suffixes)
{
    for (auto suffix : suffixes)
        if (text.ends_with(suffix)) return true;
    return false;
}

} // namespace

bool MpvButton::isVideoUrl(std::string_view url)
{
    if (!url.starts_with("http://") && !url.starts_with("https://")) return false;
    const std::string host = urlutils::hostOf(url);
    const std::string path = urlutils::pathOf(url);

    if (host == "youtube.com" || host == "m.youtube.com" || host == "music.youtube.com")
        return (path.starts_with("/watch") && path.find("v=") != std::string::npos)
            || startsWithAny(path, {"/shorts/", "/live/", "/embed/", "/playlist?"});
    if (host == "youtu.be") return path.size() > 1;
    if (host == "vimeo.com") return path.size() > 1 && path[1] >= '0' && path[1] <= '9';
    if (host == "twitch.tv") return path.size() > 1 && !startsWithAny(path, {"/directory", "/settings", "/search"});
    if (host == "dailymotion.com") return path.starts_with("/video/");

    std::string_view file = path;
    if (const auto query = file.find_first_of("?#"); query != std::string_view::npos) file = file.substr(0, query);
    return endsWithAny(file, {".mp4", ".webm", ".mkv", ".mov", ".m3u8", ".mp3", ".ogg", ".opus", ".flac"});
}

std::optional<std::string> MpvButton::findProgram(const std::string& program)
{
    if (program.empty()) return std::nullopt;
    if (program.find('/') != std::string::npos)
        return access(program.c_str(), X_OK) == 0 ? std::optional<std::string>(program) : std::nullopt;

    const char* pathVariable = std::getenv("PATH");
    std::stringstream folders(pathVariable != nullptr ? pathVariable : "/usr/local/bin:/usr/bin:/bin");
    std::string folder;
    while (std::getline(folders, folder, ':')) {
        if (folder.empty()) continue;
        const std::string candidate = folder + "/" + program;
        if (access(candidate.c_str(), X_OK) == 0) return candidate;
    }
    return std::nullopt;
}

MpvButton::LaunchResult MpvButton::launch(const std::string& url, const std::string& program, const std::string& extraArgs)
{
    const auto executable = findProgram(program);
    if (!executable) return LaunchResult::NotFound;

    // Everything is prepared before spawning: the child only execs.
    std::vector<std::string> words{*executable};
    std::istringstream split(extraArgs);
    for (std::string word; split >> word;) words.push_back(word);
    words.push_back("--");
    words.push_back(url);

    std::vector<char*> argv;
    for (auto& word : words) argv.push_back(word.data());
    argv.push_back(nullptr);

    posix_spawnattr_t attributes;
    posix_spawnattr_init(&attributes);
    posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETSID);   // its own session: closing us leaves it playing

    pid_t pid = 0;
    const int error = posix_spawn(&pid, executable->c_str(), nullptr, &attributes, argv.data(), environ);
    posix_spawnattr_destroy(&attributes);
    if (error != 0) return LaunchResult::Failed;

    // Collect its exit status when it ends, so no zombie process is left behind.
    std::thread([pid] { waitpid(pid, nullptr, 0); }).detach();
    return LaunchResult::Started;
}

std::string MpvButton::pauseMediaScript()
{
    return "document.querySelectorAll('video, audio').forEach(function (m) { m.pause(); });";
}
