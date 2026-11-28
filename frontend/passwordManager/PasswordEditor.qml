import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Edits a saved login's user name and password.
Popup {
    id: editor
    required property PasswordManagerWrap logic
    property int login: -1

    function edit(index, password) {
        login = index
        nameField.text = logic.usernameOf(index)
        passwordField.text = password
        error.text = ""
        open()
        passwordField.forceActiveFocus()
    }
    function save() {
        if (logic.edit(login, nameField.text, passwordField.text)) close()
        else error.text = qsTr("Enter a password.")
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
            text: qsTr("Edit saved password")
            color: Theme.text
            font.pixelSize: Theme.titleSize
            font.bold: true
        }
        Text { text: qsTr("User name"); color: Theme.text; font.pixelSize: Theme.bodySize }
        TextField { id: nameField; Layout.fillWidth: true; selectByMouse: true; onAccepted: editor.save() }
        Text { text: qsTr("Password"); color: Theme.text; font.pixelSize: Theme.bodySize }
        RowLayout {
            Layout.fillWidth: true
            TextField {
                id: passwordField
                Layout.fillWidth: true
                selectByMouse: true
                echoMode: showBox.checked ? TextInput.Normal : TextInput.Password
                onAccepted: editor.save()
            }
            CheckBox { id: showBox; text: qsTr("Show") }
        }
        Text {
            id: error
            visible: text.length > 0
            color: Theme.danger
            font.pixelSize: Theme.smallSize + 1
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
