import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Asks for the app lock password at start, in a small window of its own; the browser window opens
// only once it is right. Closing this window quits.
ApplicationWindow {
    id: lockWindow
    readonly property bool locked: logic.locked
    signal unlocked()

    // Its own top-level window: tied to the browser window, it would stay hidden with it.
    transientParent: null
    width: 440
    height: 340
    minimumWidth: 360
    minimumHeight: 260
    visible: logic.locked
    title: qsTr("LiteWeb is locked")
    color: Theme.windowBg

    // The same control colours as the browser window.
    palette.window: Theme.panelBg
    palette.windowText: Theme.text
    palette.base: Theme.fieldBg
    palette.text: Theme.text
    palette.button: Theme.toolbarBg
    palette.buttonText: Theme.text
    palette.highlight: Theme.accent
    palette.highlightedText: Theme.textOnAccent
    palette.placeholderText: Theme.textMuted
    palette.light: Theme.panelBorder
    palette.midlight: Theme.panelBorder
    palette.mid: Theme.divider
    palette.dark: Theme.windowBg
    palette.shadow: Theme.shadow

    AppLockWrap {
        id: logic
        onUnlocked: lockWindow.unlocked()
    }

    onClosing: if (logic.locked) Qt.quit()
    onVisibleChanged: if (visible) password.forceActiveFocus()

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(320, parent.width - 48)
        spacing: 12

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("LiteWeb is locked")
            color: Theme.text
            font.pixelSize: Theme.titleSize + 2
            font.bold: true
        }
        Text {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("Enter the password to open it.")
            color: Theme.textMuted
            font.pixelSize: Theme.bodySize
        }
        TextField {
            id: password
            Layout.fillWidth: true
            Layout.topMargin: 6
            echoMode: TextInput.Password
            placeholderText: qsTr("Password")
            enabled: !logic.busy
            focus: true
            onAccepted: logic.unlock(text)
        }
        Text {
            Layout.fillWidth: true
            visible: logic.error.length > 0
            text: logic.error
            color: Theme.danger
            font.pixelSize: Theme.smallSize + 1
            horizontalAlignment: Text.AlignHCenter
        }
        Button {
            Layout.alignment: Qt.AlignHCenter
            text: logic.busy ? qsTr("Checking…") : qsTr("Unlock")
            enabled: !logic.busy
            onClicked: logic.unlock(password.text)
        }
        Button {
            Layout.alignment: Qt.AlignHCenter
            flat: true
            text: qsTr("Forgot password?")
            enabled: !logic.busy
            onClicked: confirmReset.open()
        }
    }

    Popup {
        id: confirmReset
        anchors.centerIn: Overlay.overlay
        width: lockWindow.width - 32
        modal: true
        focus: true
        padding: 18
        background: Rectangle {
            radius: Theme.panelRadius
            color: Theme.panelBg
            border.color: Theme.panelBorder
        }
        ColumnLayout {
            anchors.fill: parent
            spacing: 10
            Text {
                text: qsTr("Reset LiteWeb?")
                color: Theme.text
                font.pixelSize: Theme.titleSize
                font.bold: true
            }
            Text {
                Layout.fillWidth: true
                text: qsTr("Without the password the only way in is a reset. It deletes for good: settings and the "
                           + "app lock, open tabs, bookmarks, new tab shortcuts, history, saved passwords, cookies, "
                           + "site data and the cache. Downloaded files are kept.")
                color: Theme.text
                font.pixelSize: Theme.bodySize
                wrapMode: Text.WordWrap
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                spacing: 8
                Button { text: qsTr("Cancel"); onClicked: confirmReset.close() }
                Button {
                    text: qsTr("Delete everything and reset")
                    onClicked: {
                        confirmReset.close()
                        logic.resetBrowser()
                    }
                }
            }
        }
    }

    Connections {
        target: logic
        function onErrorChanged() {
            if (logic.error.length === 0) return
            password.selectAll()
            password.forceActiveFocus()
        }
    }
}
