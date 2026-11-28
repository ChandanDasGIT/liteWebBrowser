import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// "Save password for example.com?" after a login form was sent, at the top of the page.
Rectangle {
    id: bar
    required property BrowserViewWrap logic

    visible: logic.passwordOffered
    implicitHeight: row.implicitHeight + 16
    color: Theme.panelBg
    border.color: Theme.panelBorder

    RowLayout {
        id: row
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 10
        spacing: 10

        Text {
            Layout.fillWidth: true
            text: bar.logic.offeredUpdate
                  ? qsTr("Update the saved password for %1 on %2?").arg(bar.logic.offeredUsername).arg(bar.logic.offeredSite)
                  : bar.logic.offeredUsername.length > 0
                    ? qsTr("Save the password for %1 on %2?").arg(bar.logic.offeredUsername).arg(bar.logic.offeredSite)
                    : qsTr("Save the password for %1?").arg(bar.logic.offeredSite)
            color: Theme.text
            font.pixelSize: Theme.bodySize
            elide: Text.ElideRight
        }
        Button { text: bar.logic.offeredUpdate ? qsTr("Update") : qsTr("Save"); onClicked: bar.logic.savePassword() }
        Button { visible: !bar.logic.offeredUpdate; text: qsTr("Never for this site"); onClicked: bar.logic.neverSavePassword() }
        Button { text: qsTr("Not now"); onClicked: bar.logic.dismissPassword() }
    }
}
