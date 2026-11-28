import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtWebEngine

// Find in page (Ctrl+F), at the top right of the page. Enter: next match, Shift+Enter: previous,
// Escape: close.
Rectangle {
    id: bar
    property WebEngineView view: null
    property int matches: 0
    property int current: 0

    function open() {
        visible = true
        field.forceActiveFocus()
        field.selectAll()
        if (field.text.length > 0) find(false)
    }
    function close() {
        visible = false
        if (view !== null) {
            view.findText("")
            view.forceActiveFocus()
        }
    }
    function find(backward) {
        if (view === null) return
        if (backward) view.findText(field.text, WebEngineView.FindBackward)
        else view.findText(field.text)
    }

    visible: false
    width: 380
    height: 44
    radius: Theme.panelRadius
    color: Theme.panelBg
    border.color: Theme.panelBorder

    Connections {
        target: bar.view
        function onFindTextFinished(result) {
            bar.matches = result.numberOfMatches
            bar.current = result.activeMatch
        }
    }
    onViewChanged: close()

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 6
        spacing: 4

        TextField {
            id: field
            Layout.fillWidth: true
            placeholderText: qsTr("Find in page")
            selectByMouse: true
            background: Item {}
            color: Theme.text
            onTextEdited: bar.find(false)
            Keys.onReturnPressed: (event) => bar.find(event.modifiers & Qt.ShiftModifier)
            Keys.onEnterPressed: (event) => bar.find(event.modifiers & Qt.ShiftModifier)
            Keys.onEscapePressed: bar.close()
        }
        Text {
            visible: field.text.length > 0
            text: bar.matches > 0 ? qsTr("%1 of %2").arg(bar.current).arg(bar.matches) : qsTr("No results")
            color: Theme.textMuted
            font.pixelSize: Theme.smallSize + 1
        }
        IconButton { size: 28; glyph: Icons.up; tooltip: qsTr("Previous (Shift+Enter)"); onClicked: bar.find(true) }
        IconButton { size: 28; glyph: Icons.down; tooltip: qsTr("Next (Enter)"); onClicked: bar.find(false) }
        IconButton { size: 28; glyph: Icons.close; tooltip: qsTr("Close (Esc)"); onClicked: bar.close() }
    }
}
