#include "litemodetoggle.h"

#include "common/script/jsstring.h"

#include <vector>

namespace {

// The costly CSS effects, made instant or switched off. Animations and transitions are not
// removed but made to end at once (as with "reduce motion"), so content that fades in still
// shows, and spinners and menus that wait for "animationend" keep working.
constexpr std::string_view kEffectsCss =
    "*,*::before,*::after{"
    "animation-duration:0.01ms!important;animation-delay:0s!important;animation-iteration-count:1!important;"
    "transition-duration:0.01ms!important;transition-delay:0s!important;"
    "backdrop-filter:none!important;-webkit-backdrop-filter:none!important;"
    "box-shadow:none!important;text-shadow:none!important;"
    "will-change:auto!important;background-attachment:scroll!important}"
    "html{scroll-behavior:auto!important}";

constexpr std::string_view kNoImagesCss =
    "\nimg,picture,svg image,[style*=\"background-image\"]{background-image:none!important}"
    "\nimg,picture{display:none!important}";

constexpr std::string_view kNoMediaCss = "\nvideo,audio,embed,object{display:none!important}";

std::string joinList(const std::vector<std::string>& parts)
{
    std::string list;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i > 0) list += i + 1 == parts.size() ? " and " : ", ";
        list += parts[i];
    }
    return list;
}

} // namespace

LiteModeToggle::Level LiteModeToggle::toLevel(int value) noexcept
{
    switch (value) {
    case 1: return Level::Medium;
    case 2: return Level::Text;
    default: return Level::Off;
    }
}

bool LiteModeToggle::blocks(ResourceType type, const Options& options) noexcept
{
    const bool text = options.level == Level::Text;
    switch (options.level) {
    case Level::Off:
        return false;
    case Level::Medium:
    case Level::Text:
        switch (type) {
        case ResourceType::Image: return text ? options.textImages : options.mediumImages;
        case ResourceType::Stylesheet: return text && options.textStyles;
        case ResourceType::Font: return text ? options.textFonts : options.mediumFonts;
        case ResourceType::Media:
        case ResourceType::Object: return text ? options.textMedia : options.mediumMedia;
        default: return false;   // pages, frames, scripts, fetch, sockets, favicons always load
        }
    }
    return false;
}

std::string LiteModeToggle::injectionScript(const Options& options, std::string_view readableCss)
{
    if (options.level == Level::Off) return {};
    const bool text = options.level == Level::Text;
    const bool images = text ? options.textImages : options.mediumImages;
    const bool media = text ? options.textMedia : options.mediumMedia;
    const bool replaceStyles = text && options.textStyles;

    std::string css;
    if (replaceStyles) css += readableCss;
    if (!text) css += kEffectsCss;
    if (images) css += kNoImagesCss;
    if (media) css += kNoMediaCss;

    // Inline <style> blocks are not network requests, so at Text level the page's own ones are
    // switched off here. Work is batched to one pass per frame so busy pages (chats streaming
    // text) stay fast.
    std::string script;
    script += "(function () {\n";
    script += "  if (window.__liteMode) return;\n";
    script += "  window.__liteMode = true;\n";
    script += "  const css = " + jsstring::quote(css) + ";\n";
    script += "  const disablePageStyles = " + std::string(replaceStyles ? "true" : "false") + ";\n";
    script += R"JS(
  const id = "__lite_mode_style";
  let queued = false;
  function apply() {
    queued = false;
    const root = document.documentElement;
    if (!root) return;
    let style = document.getElementById(id);
    if (!style) {
      style = document.createElement("style");
      style.id = id;
      style.textContent = css;
      root.appendChild(style);
    }
    if (!disablePageStyles) return;
    for (const sheet of document.styleSheets) {
      const owner = sheet.ownerNode;
      if (owner && owner.id !== id && !sheet.disabled) sheet.disabled = true;
    }
  }
  function queue() {
    if (queued) return;
    queued = true;
    requestAnimationFrame(apply);
  }
  apply();
  new MutationObserver(queue).observe(document, { childList: true, subtree: true });
  document.addEventListener("DOMContentLoaded", apply);
})();
)JS";
    return script;
}

std::string LiteModeToggle::levelName(Level level)
{
    switch (level) {
    case Level::Medium: return "Medium";
    case Level::Text: return "Text only";
    case Level::Off: break;
    }
    return "Off";
}

std::string LiteModeToggle::summary(const Options& options)
{
    if (options.level == Level::Off) return "Lite mode: off";

    std::vector<std::string> parts;
    if (options.level == Level::Medium) {
        parts.emplace_back("effects");
        if (options.mediumImages) parts.emplace_back("images");
        if (options.mediumFonts) parts.emplace_back("fonts");
        if (options.mediumMedia) parts.emplace_back("media");
    } else {
        if (options.textImages) parts.emplace_back("images");
        if (options.textStyles) parts.emplace_back("styles");
        if (options.textFonts) parts.emplace_back("fonts");
        if (options.textMedia) parts.emplace_back("media");
    }
    const std::string head = "Lite mode, " + levelName(options.level);
    if (parts.empty()) return head + " (nothing blocked: choose what in Settings)";
    return head + ": " + joinList(parts) + " off";
}
