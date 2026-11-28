pragma Singleton
import QtQuick

// Every colour and size of the app lives here, in frontend/theme/. Use it anywhere as Theme.windowBg,
// Theme.accent, ... Dark or light follows Settings (System follows the desktop).
QtObject {
    readonly property bool dark: AppSettingsWrap.darkTheme

    // ---- surfaces ----
    // The frame (tab strip, sidebar) is the darkest; the active tab and the toolbar share one
    // colour so they read as one piece, as in Chromium-style browsers.
    readonly property color windowBg:        dark ? "#15161a" : "#dfe1e5"
    readonly property color tabStripBg:      dark ? "#15161a" : "#dfe1e5"
    readonly property color toolbarBg:       dark ? "#25262b" : "#ffffff"
    readonly property color panelBg:         dark ? "#2b2c32" : "#ffffff"
    readonly property color panelBorder:     dark ? "#3b3c43" : "#d3d5da"
    readonly property color divider:         dark ? "#34353b" : "#d6d8dc"
    readonly property color hoverOverlay:    dark ? "#1affffff" : "#14000000"
    readonly property color pressedOverlay:  dark ? "#2affffff" : "#22000000"
    readonly property color shadow:          dark ? "#80000000" : "#30000000"

    // ---- tabs ----
    readonly property color tabActiveBg:     toolbarBg
    readonly property color tabHoverBg:      dark ? "#1e1f24" : "#eceef1"
    readonly property color tabSeparator:    dark ? "#3a3b41" : "#b9bcc2"

    // ---- url bar and fields ----
    readonly property color fieldBg:         dark ? "#1a1b1f" : "#f0f1f4"
    readonly property color fieldBgHover:    dark ? "#1e1f24" : "#e7e9ed"
    readonly property color fieldBgFocus:    dark ? "#141519" : "#ffffff"
    readonly property color fieldBorderFocus: accent

    // ---- text ----
    readonly property color text:            dark ? "#e8e8ec" : "#1d1e22"
    readonly property color textMuted:       dark ? "#9a9ba3" : "#5f6168"
    readonly property color textDisabled:    dark ? "#5c5d63" : "#a9abb1"
    readonly property color textOnAccent:    "#ffffff"

    // ---- states & accents ----
    readonly property color accent:          dark ? "#8a9bff" : "#4256e0"
    readonly property color accentSoft:      dark ? "#2d3360" : "#e2e6ff"
    readonly property color selectionBg:     dark ? "#34407a" : "#c8d0ff"
    readonly property color shieldUp:        dark ? "#ff7a45" : "#e8561f"
    readonly property color shieldDown:      textMuted
    readonly property color badgeBg:         dark ? "#ff7a45" : "#e8561f"
    readonly property color danger:          dark ? "#ff6b6b" : "#d63a3a"

    // ---- new tab page ----
    readonly property color ntpTop:          dark ? "#1d2140" : "#dfe5ff"
    readonly property color ntpBottom:       dark ? "#141519" : "#f7f8fb"

    // ---- sizes ----
    readonly property int tabStripHeight:    40
    readonly property int toolbarHeight:     46
    readonly property int tabMinWidth:       72
    readonly property int tabMaxWidth:       240
    readonly property int pinnedTabWidth:    42
    readonly property int tabRadius:         8
    readonly property int verticalTabHeight: 36
    readonly property int sidebarCollapsedWidth: 54
    readonly property int fieldHeight:       34
    readonly property int fieldRadius:       10
    readonly property int buttonSize:        32
    readonly property int iconSize:          16
    readonly property int bodySize:          13
    readonly property int smallSize:         11
    readonly property int titleSize:         18
    readonly property int iconFontSize:      17
    readonly property int panelRadius:       12
}
