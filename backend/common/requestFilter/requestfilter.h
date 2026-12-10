#pragma once

#include "common/adblock/adblockengine.h"
#include "common/requestFilter/resourcetype.h"
#include "topBar/litemodetoggle.h"

#include <memory>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

// Decides, for every request any tab makes, whether it loads. Two reasons to stop one:
// the ad blocker (unless Shields are down for that site) and lite mode.
class RequestFilter {
public:
    enum class Verdict { Allow, BlockAd, BlockLite };

    struct Request {
        std::string_view url;
        std::string_view firstPartyUrl;     // the page that asked for it
        ResourceType type = ResourceType::Other;
    };

    void setLite(const LiteModeToggle::Options& options) { m_lite = options; }
    void setShields(bool enabled, const std::vector<std::string>& disabledHosts);
    void setEngine(std::shared_ptr<const AdblockEngine> engine) { m_engine = std::move(engine); }
    bool hasEngine() const noexcept { return m_engine != nullptr; }

    Verdict check(const Request& request) const;

    // Shields are up when blocking is on and the page's site is not in the "Shields down" list.
    bool shieldsUpFor(std::string_view pageUrl) const;

    std::string cosmeticCss(std::string_view pageUrl) const;
    std::string genericCss(std::string_view pageUrl, std::string_view classes, std::string_view ids) const;

    // uBlock Origin's scriptlets run only on the sites listed in the .cpp (YouTube's), where
    // address blocking cannot stop the video ads. One page script per site with Shields up,
    // to run in the page's own world when each page is created.
    struct SiteScript {
        std::string name;
        std::string source;         // starts with a header whose @match limits it to the site
    };
    std::vector<SiteScript> scriptletScripts() const;

private:
    LiteModeToggle::Options m_lite;
    bool m_shieldsEnabled = true;
    std::unordered_set<std::string> m_disabledHosts;
    std::shared_ptr<const AdblockEngine> m_engine;
};
