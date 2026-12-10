import QtQuick
import QtWebEngine

// A small window a page opened for itself (a "Sign in with …" pop-up). It keeps its link to the
// page that opened it, so the sign-in can report back; it closes when the page closes it.
Window {
    id: popup
    property TabBarWrap tabs: null
    // The opening page's profile: a private window's pop-ups stay private.
    required property WebEngineProfile webProfile
    readonly property alias view: popupView

    // Uses the size the page asked for, if any.
    function place(geometry) {
        if (geometry.width > 100 && geometry.height > 100) {
            width = geometry.width
            height = geometry.height
        }
    }

    width: 520
    height: 680
    visible: true
    title: popupView.title
    color: Theme.windowBg

    onClosing: destroy()

    // A private window's pop-up closes with it, as its off-the-record profile goes.
    Connections {
        target: popup.tabs
        function onWindowGoing() { popup.close() }
    }

    WebEngineView {
        id: popupView
        anchors.fill: parent
        profile: popup.webProfile
        onWindowCloseRequested: popup.close()
        // Links the pop-up opens go to tabs of the main window.
        onNewWindowRequested: (request) => {
            if (popup.tabs !== null) popup.tabs.openFromPage(request.requestedUrl, request.destination)
        }
    }
}
