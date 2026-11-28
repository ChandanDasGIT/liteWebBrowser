#include "appmenu.h"

#include <array>
#include <cmath>

namespace {
constexpr std::array<double, 17> kSteps{0.25, 0.33, 0.5, 0.67, 0.75, 0.8, 0.9, 1.0, 1.1, 1.25, 1.5, 1.75, 2.0, 2.5, 3.0, 4.0, 5.0};
constexpr double kTolerance = 0.005;
}

double AppMenu::zoomIn(double factor)
{
    for (double step : kSteps)
        if (step > factor + kTolerance) return step;
    return kSteps.back();
}

double AppMenu::zoomOut(double factor)
{
    for (auto it = kSteps.rbegin(); it != kSteps.rend(); ++it)
        if (*it < factor - kTolerance) return *it;
    return kSteps.front();
}

std::string AppMenu::zoomText(double factor)
{
    return std::to_string(static_cast<int>(std::lround(factor * 100.0))) + "%";
}
