#pragma once

#include <optional>
#include <string>
#include <string_view>

// Hands a video page to the mpv player (mpv plays YouTube and others through yt-dlp).
class MpvButton {
public:
    enum class LaunchResult { Started, NotFound, Failed };

    // YouTube watch / shorts / live pages, youtu.be links, Vimeo, Twitch, Dailymotion,
    // and direct links to media files.
    static bool isVideoUrl(std::string_view url);

    // Starts mpv detached from the browser (it keeps playing if the browser closes).
    // program is "mpv" or a full path; extraArgs are split on spaces.
    static LaunchResult launch(const std::string& url, const std::string& program, const std::string& extraArgs);

    // The full path of program, looked up in PATH unless it already holds a '/'.
    static std::optional<std::string> findProgram(const std::string& program);

    // Pauses every video and audio element of the page (run before handing it to mpv).
    static std::string pauseMediaScript();
};
