import QtQuick
import QtWebEngine

// "Open in mpv", shown on video pages (YouTube, Vimeo, Twitch, ...). Pauses the page's own
// player and hands the address to mpv.
IconButton {
    id: button
    property WebEngineView view: null

    function openActivePage() {
        if (view === null || !logic.isVideoUrl(view.url)) return
        view.runJavaScript(logic.pauseMediaScript)
        logic.open(view.url)
    }

    visible: view !== null && logic.isVideoUrl(view.url)
    glyph: Icons.play
    glyphSize: 14
    tooltip: qsTr("Open in mpv (Ctrl+Shift+M)")
    onClicked: openActivePage()

    MpvButtonWrap { id: logic }
}
