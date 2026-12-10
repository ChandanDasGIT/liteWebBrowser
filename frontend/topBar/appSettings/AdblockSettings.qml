pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The filter lists the Shields use (Settings > Shields), their state, and "Update now".
ColumnLayout {
    id: page
    spacing: 10

    AdblockSettingsWrap { id: logic }

    Text {
        Layout.fillWidth: true
        visible: !logic.available
        text: qsTr("This build has no ad blocker: install Rust (cargo) and build again.")
        color: Theme.danger
        font.pixelSize: Theme.bodySize
        wrapMode: Text.WordWrap
    }

    Text {
        Layout.topMargin: 8
        text: qsTr("Filter lists")
        color: Theme.text
        font.pixelSize: Theme.bodySize + 3
        font.bold: true
    }

    Repeater {
        model: logic.lists
        delegate: RowLayout {
            id: row
            required property var modelData
            Layout.fillWidth: true
            Text {
                Layout.fillWidth: true
                text: row.modelData.name
                color: Theme.text
                font.pixelSize: Theme.bodySize + 1
                wrapMode: Text.WordWrap
            }
            Switch {
                enabled: logic.available
                checked: row.modelData.enabled
                onToggled: logic.setListEnabled(row.modelData.id, checked)
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.topMargin: 6
        spacing: 10
        BusyIndicator {
            visible: logic.busy
            running: visible
            Layout.preferredWidth: 22
            Layout.preferredHeight: 22
            padding: 0
        }
        Text {
            Layout.fillWidth: true
            text: logic.status
            color: Theme.textMuted
            font.pixelSize: Theme.smallSize + 1
            wrapMode: Text.WordWrap
        }
        Button {
            text: qsTr("Update now")
            enabled: logic.available && !logic.busy
            onClicked: logic.updateNow()
        }
    }

    Text {
        Layout.fillWidth: true
        visible: logic.available
        text: logic.scriptletStatus
        color: Theme.textMuted
        font.pixelSize: Theme.smallSize + 1
        wrapMode: Text.WordWrap
    }

    Text {
        Layout.fillWidth: true
        text: qsTr("Lists refresh by themselves every four days. Blocking applies to pages loaded after a change.")
        color: Theme.textMuted
        font.pixelSize: Theme.smallSize + 1
        wrapMode: Text.WordWrap
    }
}
