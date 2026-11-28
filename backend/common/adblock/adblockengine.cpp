#include "adblockengine.h"

#ifdef BROWSER_HAS_ADBLOCK
#include "adblock_rust.h"
#endif

namespace {

#ifdef BROWSER_HAS_ADBLOCK
// Takes over a string the library returned.
std::string adopt(char* text)
{
    if (text == nullptr) return {};
    std::string out(text);
    adblock_string_free(text);
    return out;
}
#endif

} // namespace

bool AdblockEngine::available() noexcept
{
#ifdef BROWSER_HAS_ADBLOCK
    return true;
#else
    return false;
#endif
}

std::shared_ptr<const AdblockEngine> AdblockEngine::build(const std::string& rules)
{
#ifdef BROWSER_HAS_ADBLOCK
    AdblockRustEngine* engine = adblock_engine_new(rules.data(), rules.size());
    if (engine == nullptr) return nullptr;
    return std::shared_ptr<const AdblockEngine>(new AdblockEngine(engine));
#else
    (void)rules;
    return nullptr;
#endif
}

AdblockEngine::~AdblockEngine()
{
#ifdef BROWSER_HAS_ADBLOCK
    adblock_engine_free(m_engine);
#endif
}

bool AdblockEngine::shouldBlock(std::string_view url, std::string_view sourceUrl, ResourceType type) const
{
#ifdef BROWSER_HAS_ADBLOCK
    const std::string urlText(url);
    const std::string sourceText(sourceUrl);
    return adblock_should_block(m_engine, urlText.c_str(), sourceText.c_str(), requestTypeName(type)) != 0;
#else
    (void)url; (void)sourceUrl; (void)type;
    return false;
#endif
}

std::string AdblockEngine::cosmeticCss(std::string_view pageUrl) const
{
#ifdef BROWSER_HAS_ADBLOCK
    const std::string urlText(pageUrl);
    return adopt(adblock_cosmetic_css(m_engine, urlText.c_str()));
#else
    (void)pageUrl;
    return {};
#endif
}

std::string AdblockEngine::genericCss(std::string_view pageUrl, std::string_view classes, std::string_view ids) const
{
#ifdef BROWSER_HAS_ADBLOCK
    const std::string urlText(pageUrl);
    const std::string classText(classes);
    const std::string idText(ids);
    return adopt(adblock_generic_css(m_engine, urlText.c_str(), classText.c_str(), idText.c_str()));
#else
    (void)pageUrl; (void)classes; (void)ids;
    return {};
#endif
}

const char* AdblockEngine::requestTypeName(ResourceType type) noexcept
{
    switch (type) {
    case ResourceType::MainFrame: return "document";
    case ResourceType::SubFrame: return "sub_frame";
    case ResourceType::Stylesheet: return "stylesheet";
    case ResourceType::Script: return "script";
    case ResourceType::Image: return "image";
    case ResourceType::Favicon: return "image";
    case ResourceType::Font: return "font";
    case ResourceType::Media: return "media";
    case ResourceType::Object: return "object";
    case ResourceType::Xhr: return "xmlhttprequest";
    case ResourceType::WebSocket: return "websocket";
    case ResourceType::Ping: return "ping";
    case ResourceType::Worker: return "script";
    case ResourceType::Other: return "other";
    }
    return "other";
}
