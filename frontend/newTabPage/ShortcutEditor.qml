import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Adds or edits a new tab page shortcut: its name and address.
Popup {
    id: editor
    required property NewTabPageWrap logic
    // The shortcut being edited, or -1 while adding.
    property int index: -1

    function add() { show(-1, "", "") }
    function edit(i, title, url) { show(i, title, url) }
    function show(i, title, url) {
        index = i
        nameField.text = title
        addressField.text = url
        error.text = ""
        open()
        if (i < 0) addressField.forceActiveFocus()
        else nameField.forceActiveFocus()
    }
    function save() {
        const ok = index < 0 ? logic.addShortcut(nameField.text, addressField.text)
                             : logic.editShortcut(index, nameField.text, addressField.text)
        if (ok) close()
        else error.text = qsTr("Enter an address, like example.com.")
    }

    anchors.centerIn: Overlay.overlay
    width: 420
    modal: true
    focus: true
    padding: 20
    background: Rectangle {
        radius: Theme.panelRadius
        color: Theme.panelBg
        border.color: Theme.panelBorder
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        Text {
            text: editor.index < 0 ? qsTr("Add shortcut") : qsTr("Edit shortcut")
            color: Theme.text
            font.pixelSize: Theme.titleSize
            font.bold: true
        }
        Text { text: qsTr("Name"); color: Theme.text; font.pixelSize: Theme.bodySize }
        TextField {
            id: nameField
            Layout.fillWidth: true
            selectByMouse: true
            placeholderText: qsTr("Taken from the address if empty")
            onAccepted: editor.save()
        }
        Text { text: qsTr("Address"); color: Theme.text; font.pixelSize: Theme.bodySize }
        TextField {
            id: addressField
            Layout.fillWidth: true
            selectByMouse: true
            placeholderText: "example.com"
            onAccepted: editor.save()
        }
        Text {
            id: error
            Layout.fillWidth: true
            visible: text.length > 0
            color: Theme.danger
            font.pixelSize: Theme.smallSize + 1
            wrapMode: Text.WordWrap
        }
        RowLayout {
            Layout.alignment: Qt.AlignRight
            Layout.topMargin: 6
            spacing: 8
            Button { text: qsTr("Cancel"); onClicked: editor.close() }
            Button { text: qsTr("Save"); onClicked: editor.save() }
        }
    }
}
