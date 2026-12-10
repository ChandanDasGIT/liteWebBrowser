#pragma once

#include "common/requestFilter/resourcetype.h"

#include <memory>
#include <string>
#include <string_view>
#include <vector>

struct AdblockRustEngine;

// brave/adblock-rust (dependencies/adblockRust) behind a C++ class. Built once from the filter
// lists, then only read, so one engine can be shared by every tab.
// Without cargo at build time the class still exists but blocks nothing (available() is false).
class AdblockEngine {
public:
    static bool available() noexcept;

    struct List {
        std::string text;
        bool trusted = false;       // its rules may use the trusted scriptlets
    };

    // Slow (about a second for the default lists): call it off the UI thread.
    // resources: the scriptlet list (resources.json); empty leaves the engine without scriptlets.
    static std::shared_ptr<const AdblockEngine> build(const std::vector<List>& lists, const std::string& resources);

    ~AdblockEngine();
    AdblockEngine(const AdblockEngine&) = delete;
    AdblockEngine& operator=(const AdblockEngine&) = delete;

    bool shouldBlock(std::string_view url, std::string_view sourceUrl, ResourceType type) const;

    // CSS hiding the ad elements that the lists name for this site.
    std::string cosmeticCss(std::string_view pageUrl) const;
    // CSS for the generic hiding rules that match the page's classes and ids (newline separated).
    std::string genericCss(std::string_view pageUrl, std::string_view classes, std::string_view ids) const;
    // The scriptlets the lists name for this page, as one script for the page's own world.
    std::string scriptletScript(std::string_view pageUrl) const;

    static const char* requestTypeName(ResourceType type) noexcept;

private:
    explicit AdblockEngine(AdblockRustEngine* engine) noexcept : m_engine(engine) {}

    AdblockRustEngine* m_engine = nullptr;
};
