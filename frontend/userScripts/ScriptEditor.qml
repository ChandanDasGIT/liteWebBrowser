import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Writes or edits a user script's source. A new script starts from a template; its file is named
// after its @name when first saved.
Popup {
    id: editor
    required property UserScriptsWrap logic
    // The script's file, or "" for a new one.
    property string file: ""

    function create() {
        file = ""
        code.text = logic.templateSource()
        open()
        code.forceActiveFocus()
    }
    function edit(name) {
        file = name
        code.text = logic.sourceOf(name)
        open()
        code.forceActiveFocus()
    }
    function save() {
        const written = logic.save(file, code.text)
        if (written.length > 0) close()
    }

    anchors.centerIn: Overlay.overlay
    width: Math.min(820, parent ? parent.width - 40 : 820)
    height: Math.min(620, parent ? parent.height - 40 : 620)
    modal: true
    focus: true
    padding: 18
    closePolicy: Popup.CloseOnEscape
    background: Rectangle {
        radius: Theme.panelRadius
        color: Theme.panelBg
        border.color: Theme.panelBorder
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 10
        Text {
            text: editor.file.length > 0 ? editor.file : qsTr("New script")
            color: Theme.text
            font.pixelSize: Theme.titleSize
            font.bold: true
        }
        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            background: Rectangle {
                radius: 8
                color: Theme.fieldBg
                border.color: code.activeFocus ? Theme.fieldBorderFocus : Theme.panelBorder
            }
            TextArea {
                id: code
                font.family: "monospace"
                font.pixelSize: Theme.bodySize
                color: Theme.text
                selectByMouse: true
                wrapMode: TextEdit.NoWrap
                tabStopDistance: fontMetrics.averageCharacterWidth * 4
                background: null
                Keys.onPressed: (event) => {
                    if (event.key === Qt.Key_S && (event.modifiers & Qt.ControlModifier)) {
                        editor.save()
                        event.accepted = true
                    }
                }
                FontMetrics { id: fontMetrics; font: code.font }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Text {
                Layout.fillWidth: true
                text: qsTr("Ctrl+S saves. Reload a page to run the new version.")
                color: Theme.textMuted
                font.pixelSize: Theme.smallSize + 1
            }
            Button { text: qsTr("Cancel"); onClicked: editor.close() }
            Button { text: qsTr("Save"); onClicked: editor.save() }
        }
    }
}
