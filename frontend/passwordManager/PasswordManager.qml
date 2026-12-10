pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The saved passwords, shown in their own tab (browser://passwords). The passwords are encrypted with
// a key from the system keyring; showing, copying or exporting them asks for the app lock password
// while the lock is on.
Rectangle {
    id: manager
    color: Theme.panelBg

    PasswordManagerWrap { id: logic }

    // Passwords shown in the list, by login.
    property var shown: ({})
    // What to do once the app lock password was right: ["show" | "copy" | "edit" | "export", login].
    property var pending: null
    // The login whose ⋯ menu is open.
    property int menuLogin: -1

    function act(what, login) {
        if (logic.needsLockPassword) {
            pending = [what, login]
            lockCheck.open()
            return
        }
        if (what === "copy") {
            logic.copyPassword(login)
        } else if (what === "edit") {
            editor.edit(login, logic.password(login))
        } else if (what === "export") {
            picker.openPicker(true)
        } else {
            const next = Object.assign({}, shown)
            if (next[login] !== undefined) delete next[login]
            else next[login] = logic.password(login)
            shown = next
        }
    }

    Connections {
        target: logic
        function onLockChecked(ok) {
            if (!ok) {
                lockError.text = qsTr("Wrong password.")
                return
            }
            lockCheck.close()
            const job = manager.pending
            manager.pending = null
            if (job) manager.act(job[0], job[1])
        }
        function onCountsChanged() { manager.shown = ({}) }
    }

    ColumnLayout {
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.topMargin: 24
        anchors.bottomMargin: 16
        width: Math.min(900, parent.width - 32)
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Text {
                text: qsTr("Passwords")
                color: Theme.text
                font.pixelSize: Theme.titleSize + 2
                font.bold: true
            }
            Item { Layout.fillWidth: true }
            TextField {
                Layout.preferredWidth: 260
                placeholderText: qsTr("Search passwords")
                selectByMouse: true
                onTextChanged: logic.search = text
                Keys.onEscapePressed: text = ""
            }
            Button { text: qsTr("Import…"); onClicked: picker.openPicker(false) }
            Button { text: qsTr("Export…"); onClicked: manager.act("export", -1) }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            Text {
                Layout.fillWidth: true
                text: qsTr("Offer to save passwords")
                color: Theme.text
                font.pixelSize: Theme.bodySize + 1
            }
            Switch {
                checked: AppSettingsWrap.offerPasswords
                enabled: logic.keyringAvailable
                onToggled: AppSettingsWrap.offerPasswords = checked
            }
        }
        Text {
            Layout.fillWidth: true
            visible: !logic.keyringAvailable
            text: qsTr("No system keyring (gnome-keyring or KWallet) was found, so LiteWeb cannot keep passwords safely "
                       + "and does not save them.")
            color: Theme.danger
            font.pixelSize: Theme.smallSize + 1
            wrapMode: Text.WordWrap
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Theme.toolbarBg
            radius: Theme.panelRadius
            clip: true

            Text {
                anchors.centerIn: parent
                width: parent.width - 48
                visible: logic.rowCount === 0
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: logic.search.length > 0 ? qsTr("No saved passwords match \"%1\".").arg(logic.search)
                                             : qsTr("No saved passwords. When you sign in to a site, LiteWeb offers to save the password.")
                color: Theme.textMuted
                font.pixelSize: Theme.bodySize + 1
            }

            ListView {
                anchors.fill: parent
                anchors.margins: 6
                model: logic
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}

                delegate: Rectangle {
                    id: row
                    required property int login
                    required property string site
                    required property string username

                    width: ListView.view.width
                    height: 40
                    radius: 6
                    color: rowMouse.containsMouse ? Theme.hoverOverlay : "transparent"

                    MouseArea { id: rowMouse; anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.NoButton }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 6
                        spacing: 12
                        Text {
                            Layout.preferredWidth: 200
                            text: row.site
                            color: Theme.text
                            font.pixelSize: Theme.bodySize + 1
                            elide: Text.ElideMiddle
                        }
                        Text {
                            Layout.preferredWidth: 160
                            text: row.username.length > 0 ? row.username : qsTr("(no user name)")
                            color: row.username.length > 0 ? Theme.text : Theme.textMuted
                            font.pixelSize: Theme.bodySize + 1
                            elide: Text.ElideRight
                        }
                        Text {
                            Layout.fillWidth: true
                            text: manager.shown[row.login] !== undefined ? manager.shown[row.login] : "••••••••"
                            color: Theme.textMuted
                            font.pixelSize: Theme.bodySize + 1
                            elide: Text.ElideRight
                        }
                        Button {
                            text: manager.shown[row.login] !== undefined ? qsTr("Hide") : qsTr("Show")
                            flat: true
                            onClicked: manager.act("show", row.login)
                        }
                        Button { text: qsTr("Copy"); flat: true; onClicked: manager.act("copy", row.login) }
                        IconButton {
                            id: moreButton
                            size: 28
                            glyph: Icons.more
                            tooltip: qsTr("More")
                            onClicked: {
                                manager.menuLogin = row.login
                                loginMenu.popup(moreButton, moreButton.width - loginMenu.width, moreButton.height)
                            }
                        }
                    }
                }
            }
        }

        Text {
            visible: logic.neverSites.length > 0
            text: qsTr("Never saved for")
            color: Theme.text
            font.pixelSize: Theme.bodySize + 1
            font.bold: true
        }
        Flow {
            Layout.fillWidth: true
            visible: logic.neverSites.length > 0
            spacing: 8
            Repeater {
                model: logic.neverSites
                delegate: Button {
                    required property string modelData
                    text: qsTr("%1  ×").arg(modelData.replace(/^https?:\/\//, ""))
                    onClicked: logic.removeNever(modelData)
                }
            }
        }
    }

    ThemedMenu {
        id: loginMenu
        width: 180
        MenuEntry { text: qsTr("Edit…"); onTriggered: manager.act("edit", manager.menuLogin) }
        MenuEntry { text: qsTr("Delete"); onTriggered: logic.remove(manager.menuLogin) }
    }

    PasswordEditor {
        id: editor
        logic: logic
    }

    FilePicker {
        id: picker
        importTitle: qsTr("Import passwords")
        exportTitle: qsTr("Export passwords")
        importHint: qsTr("Pick a passwords .csv file exported from another browser or password manager "
                         + "(Chrome, Brave, Edge, Firefox, Bitwarden).")
        defaultName: "passwords.csv"
        nameFilters: ["*.csv"]
        onFileConfirmed: (path, save) => NotifierWrap.show(save ? logic.exportFile(path) : logic.importFile(path))
    }

    // The app lock password, before passwords are shown.
    Popup {
        id: lockCheck
        anchors.centerIn: Overlay.overlay
        width: 380
        modal: true
        focus: true
        padding: 20
        onOpened: {
            lockField.text = ""
            lockError.text = ""
            lockField.forceActiveFocus()
        }
        background: Rectangle {
            radius: Theme.panelRadius
            color: Theme.panelBg
            border.color: Theme.panelBorder
        }
        ColumnLayout {
            anchors.fill: parent
            spacing: 10
            Text {
                Layout.fillWidth: true
                text: qsTr("Enter the app lock password to see saved passwords.")
                color: Theme.text
                font.pixelSize: Theme.bodySize + 1
                wrapMode: Text.WordWrap
            }
            TextField {
                id: lockField
                Layout.fillWidth: true
                echoMode: TextInput.Password
                onAccepted: logic.checkLockPassword(text)
            }
            Text {
                id: lockError
                visible: text.length > 0
                color: Theme.danger
                font.pixelSize: Theme.smallSize + 1
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                spacing: 8
                Button { text: qsTr("Cancel"); onClicked: { manager.pending = null; lockCheck.close() } }
                Button { text: qsTr("OK"); onClicked: logic.checkLockPassword(lockField.text) }
            }
        }
    }
}
