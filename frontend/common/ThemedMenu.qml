import QtQuick
import QtQuick.Controls

// A menu in the app's panel look: rounded, bordered, with a soft shadow. Use MenuEntry items in it.
Menu {
    id: menu

    topPadding: 6
    bottomPadding: 6
    leftPadding: 0
    rightPadding: 0

    background: Item {
        implicitWidth: 220

        Rectangle {
            anchors.fill: parent
            anchors.margins: -3
            anchors.topMargin: -1
            anchors.bottomMargin: -5
            radius: Theme.panelRadius + 3
            color: Theme.shadow
            opacity: 0.25
        }
        Rectangle {
            anchors.fill: parent
            anchors.margins: -1
            anchors.bottomMargin: -2
            radius: Theme.panelRadius + 1
            color: Theme.shadow
            opacity: 0.35
        }
        Rectangle {
            anchors.fill: parent
            radius: Theme.panelRadius
            color: Theme.panelBg
            border.color: Theme.panelBorder
        }
    }
}
