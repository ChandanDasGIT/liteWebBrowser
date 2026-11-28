#pragma once

#include <stddef.h>

// C interface of dependencies/adblockRust (brave/adblock-rust). Strings are UTF-8 and null terminated.
// Strings returned by the library are freed with adblock_string_free.
#ifdef __cplusplus
extern "C" {
#endif

typedef struct AdblockRustEngine AdblockRustEngine;

// Builds an engine from filter list text (all lists joined by newlines). Slow: run off the UI thread.
AdblockRustEngine* adblock_engine_new(const char* rules, size_t length);
void adblock_engine_free(AdblockRustEngine* engine);

// 1 if the request should be blocked. requestType is an adblock type name ("script", "image", ...).
int adblock_should_block(const AdblockRustEngine* engine, const char* url, const char* sourceUrl,
                         const char* requestType);

// CSS that hides the page's ad elements (rules for this site). Empty string if none.
char* adblock_cosmetic_css(const AdblockRustEngine* engine, const char* url);

// CSS for the generic hiding rules that match the given classes and ids (newline separated).
char* adblock_generic_css(const AdblockRustEngine* engine, const char* url, const char* classes, const char* ids);

void adblock_string_free(char* text);

#ifdef __cplusplus
}
#endif
