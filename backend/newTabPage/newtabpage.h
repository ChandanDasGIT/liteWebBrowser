#pragma once

#include <string>

// The page a new tab shows: clock, search and what the Shields saved so far.
class NewTabPage {
public:
    // Rough averages, as browsers with such counters use: one blocked ad or tracker saves about
    // 35 KB and 50 ms.
    static constexpr long long kBytesPerBlock = 35 * 1024;
    static constexpr long long kMillisecondsPerBlock = 50;

    static std::string countText(long long blocked);           // "12,345"
    static std::string bandwidthText(long long blocked);       // "421 MB"
    static std::string timeText(long long blocked);            // "10 minutes"
};
