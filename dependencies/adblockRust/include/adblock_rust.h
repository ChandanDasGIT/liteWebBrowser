#pragma once

#include <stddef.h>

// C interface of dependencies/adblockRust (brave/adblock-rust). Strings are UTF-8 and null terminated.
// Strings returned by the library are freed with adblock_string_free.
#ifdef __cplusplus
extern "C" {
#endif

typedef struct AdblockRustEngine AdblockRustEngine;

// Builds an engine from filter lists (slow: run off the UI thread). Each list is parsed with its
// permission bits (1 = trusted: may use uBlock Origin's trusted scriptlets). resources is the
// scriptlet list (resources.json text); null leaves the engine without scriptlets.
AdblockRustEngine* adblock_engine_new_lists(const char* const* lists, const size_t* lengths,
                                            const unsigned char* permissions, size_t count,
                                            const char* resources, size_t resourcesLength);
void adblock_engine_free(AdblockRustEngine* engine);

// 1 if the request should be blocked. requestType is an adblock type name ("script", "image", ...).
int adblock_should_block(const AdblockRustEngine* engine, const char* url, const char* sourceUrl,
                         const char* requestType);

// CSS that hides the page's ad elements (rules for this site). Empty string if none.
char* adblock_cosmetic_css(const AdblockRustEngine* engine, const char* url);

// CSS for the generic hiding rules that match the given classes and ids (newline separated).
char* adblock_generic_css(const AdblockRustEngine* engine, const char* url, const char* classes, const char* ids);

// The scriptlets the lists name for this page, as one script. Empty string if none.
char* adblock_scriptlet_script(const AdblockRustEngine* engine, const char* url);

void adblock_string_free(char* text);

#ifdef __cplusplus
}
#endif
