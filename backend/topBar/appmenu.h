#pragma once

#include <string>

// The main menu (the three-line button at the right of the toolbar). Zoom steps live here.
class AppMenu {
public:
    // The next zoom step above / below the current factor (same steps as Chromium).
    static double zoomIn(double factor);
    static double zoomOut(double factor);
    static std::string zoomText(double factor);   // "110%"
};
