import QtQuick
import QtQuick.Layouts
import QtWebEngine

// Back, forward and reload/stop for the active tab. The web view does the work itself,
// so these have no wrapper of their own.
RowLayout {
    id: buttons
    property WebEngineView view: null
    spacing: 2

    IconButton {
        glyph: Icons.back
        tooltip: qsTr("Back")
        enabled: buttons.view !== null && buttons.view.canGoBack
        onClicked: buttons.view.goBack()
    }
    IconButton {
        glyph: Icons.forward
        tooltip: qsTr("Forward")
        enabled: buttons.view !== null && buttons.view.canGoForward
        onClicked: buttons.view.goForward()
    }
    IconButton {
        readonly property bool loading: buttons.view !== null && buttons.view.loading
        glyph: loading ? Icons.stop : Icons.reload
        glyphSize: loading ? 14 : Theme.iconFontSize
        tooltip: loading ? qsTr("Stop") : qsTr("Reload")
        enabled: buttons.view !== null
        onClicked: loading ? buttons.view.stop() : buttons.view.reload()
    }
}
