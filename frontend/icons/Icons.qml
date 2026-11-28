pragma Singleton
import QtQuick

// Every icon of the app, by name. Use it anywhere like this: Text { text: Icons.back }
// Text icons are written as code points ("←"), never as literal symbols, and no other QML
// file may contain an icon symbol. They are plain Unicode drawn by the system fonts for now;
// switching to an icon font later only changes the values below.
//
// Drawn icons (shapes, not text) live next to this file in frontend/icons/:
//   ShieldIcon.qml    the Shields button in the url bar
//   SpeakerIcon.qml   a tab playing sound / muted
//   SidebarIcon.qml   collapse / expand the vertical tab sidebar
//   LiteIcon.qml      the lite mode button
QtObject {
    // ---- navigation ----
    readonly property string back:      "←"       // ←
    readonly property string forward:   "→"       // →
    readonly property string reload:    "↻"       // ↻
    readonly property string stop:      "✕"       // ✕

    // ---- tabs ----
    readonly property string plus:      "+"       // +
    readonly property string close:     "×"       // ×
    readonly property string page:      "○"       // ○ tab without a favicon

    // ---- toolbar ----
    readonly property string play:      "▶"       // ▶ open in mpv
    readonly property string menu:      "⋮"       // ⋮ main menu
    readonly property string minus:     "−"       // − zoom out
    readonly property string fullScreen: "⛶"      // ⛶ full screen
    readonly property string check:     "✓"       // ✓ checked menu entry
    readonly property string star:      "☆"       // ☆ bookmark this page
    readonly property string starFilled: "★"      // ★ page is bookmarked

    // ---- bookmark manager ----
    readonly property string folderClosed: "▸"    // ▸ closed folder
    readonly property string folderOpen:  "▾"     // ▾ open folder
    readonly property string more:      "⋯"       // ⋯ row actions

    // ---- bookmarks bar ----
    readonly property string overflow:  "»"       // » bookmarks that do not fit

    // ---- find bar ----
    readonly property string up:        "⌃"       // ⌃ previous match
    readonly property string down:      "⌄"       // ⌄ next match
}
