#pragma once

#include "common/requestFilter/resourcetype.h"

#include <string>
#include <string_view>

// Lite mode: pages load without their heavy parts while JavaScript, requests and frames still
// work, so web apps and chats keep running. Two levels:
//   Medium  keeps the page's layout and styles, and turns off the costly effects (animations,
//           transitions, blur, shadows) plus whatever heavy files are chosen (media by default)
//   Text    replaces the page's styles with a plain readable one and drops images, fonts, media
class LiteModeToggle {
public:
    enum class Level { Off = 0, Medium = 1, Text = 2 };

    struct Options {
        Level level = Level::Off;
        // Text level
        bool textImages = true;
        bool textStyles = true;
        bool textFonts = true;
        bool textMedia = true;
        // Medium level (the page's styles always stay, only their heavy effects go)
        bool mediumImages = false;
        bool mediumFonts = false;      // off by default: icon fonts would turn into words
        bool mediumMedia = true;
    };

    // Anything outside 0..2 counts as Off.
    static Level toLevel(int value) noexcept;

    static bool blocks(ResourceType type, const Options& options) noexcept;

    // The script every page runs at creation while lite mode is on, empty when it is off.
    // readableCss is resources/lite/lite.css; it replaces the page's own styles at Text level.
    static std::string injectionScript(const Options& options, std::string_view readableCss);

    // "Medium", "Text only", "Off".
    static std::string levelName(Level level);

    // "Lite mode, Medium: effects and media off" for the toggle's tooltip.
    static std::string summary(const Options& options);
};
