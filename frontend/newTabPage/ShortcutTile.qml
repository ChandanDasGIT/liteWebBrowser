import QtQuick
import QtQuick.Controls

// One site tile on the new tab page: the site's icon (its first letter until the browser knows
// the icon) and its name. The adder tile shows "+" instead. Right-click to edit or remove.
Item {
    id: tile
    property string title
    property string url
    property string letter
    property string icon
    property bool adder: false

    signal activated()
    signal editRequested()
    signal removeRequested()

    // The web engine answers "ready" with an empty image for a site it has no icon for.
    readonly property bool hasIcon: favicon.status === Image.Ready && favicon.implicitWidth > 0

    width: 96
    height: 96

    Rectangle {
        anchors.fill: parent
        radius: Theme.panelRadius
        color: mouse.pressed ? Theme.pressedOverlay : mouse.containsMouse || menu.opened ? Theme.hoverOverlay : "transparent"
    }

    Rectangle {
        id: badge
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: 12
        width: 48
        height: 48
        radius: 24
        color: Theme.fieldBgFocus
        border.color: Theme.panelBorder

        Image {
            id: favicon
            anchors.centerIn: parent
            width: 24
            height: 24
            visible: !tile.adder && tile.hasIcon
            source: tile.adder ? "" : tile.icon
            sourceSize: Qt.size(48, 48)
            fillMode: Image.PreserveAspectFit
            asynchronous: true
            cache: false        // the saved icon file is replaced when the site's icon changes
        }
        Text {
            anchors.centerIn: parent
            visible: tile.adder || !tile.hasIcon
            text: tile.adder ? Icons.plus : tile.letter
            color: tile.adder ? Theme.textMuted : Theme.accent
            font.pixelSize: tile.adder ? 24 : 20
            font.bold: !tile.adder
        }
    }

    Text {
        anchors.top: badge.bottom
        anchors.topMargin: 8
        anchors.horizontalCenter: parent.horizontalCenter
        width: parent.width - 10
        horizontalAlignment: Text.AlignHCenter
        text: tile.adder ? qsTr("Add shortcut") : tile.title
        color: tile.adder ? Theme.textMuted : Theme.text
        font.pixelSize: Theme.smallSize + 1
        elide: Text.ElideRight
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        onClicked: (event) => {
            if (event.button === Qt.RightButton) {
                if (!tile.adder) menu.popup()
            } else {
                tile.activated()
            }
        }
    }

    ToolTip.visible: mouse.containsMouse && !tile.adder
    ToolTip.delay: 600
    ToolTip.text: tile.url

    ThemedMenu {
        id: menu
        width: 180
        MenuEntry { text: qsTr("Edit…"); onTriggered: tile.editRequested() }
        MenuEntry { text: qsTr("Remove"); onTriggered: tile.removeRequested() }
    }
}
