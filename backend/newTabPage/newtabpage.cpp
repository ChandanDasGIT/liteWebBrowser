#include "newtabpage.h"

#include <cstdio>

namespace {

std::string plural(long long count, const char* unit)
{
    return std::to_string(count) + " " + unit + (count == 1 ? "" : "s");
}

} // namespace

std::string NewTabPage::countText(long long blocked)
{
    std::string digits = std::to_string(blocked < 0 ? 0 : blocked);
    for (int i = static_cast<int>(digits.size()) - 3; i > 0; i -= 3) digits.insert(static_cast<std::size_t>(i), ",");
    return digits;
}

std::string NewTabPage::bandwidthText(long long blocked)
{
    const double bytes = static_cast<double>(blocked < 0 ? 0 : blocked) * kBytesPerBlock;
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    double value = bytes;
    int unit = 0;
    while (value >= 1024.0 && unit < 4) {
        value /= 1024.0;
        ++unit;
    }
    char text[32];
    std::snprintf(text, sizeof text, value < 10.0 && unit > 0 ? "%.1f %s" : "%.0f %s", value, units[unit]);
    return text;
}

std::string NewTabPage::timeText(long long blocked)
{
    const long long seconds = (blocked < 0 ? 0 : blocked) * kMillisecondsPerBlock / 1000;
    if (seconds < 60) return plural(seconds, "second");
    if (seconds < 3600) return plural(seconds / 60, "minute");
    if (seconds < 86400) return plural(seconds / 3600, "hour");
    return plural(seconds / 86400, "day");
}
