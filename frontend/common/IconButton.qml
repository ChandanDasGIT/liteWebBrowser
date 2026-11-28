import QtQuick
import QtQuick.Controls

// A round toolbar button with a text icon (Icons.*) or a drawn one put inside it.
// "active" lights it in the accent colour (a toggle that is on: lite mode).
ToolButton {
    id: button
    property string glyph: ""
    property string tooltip: ""
    property int size: Theme.buttonSize
    property int glyphSize: Theme.iconFontSize
    property bool active: false
    property color glyphColor: active ? Theme.accent : Theme.text
    // A drawn icon (ShieldIcon, SidebarIcon, ...) shown centred instead of the glyph.
    default property alias drawn: holder.data
    // Things placed over the whole button by their own x/y (a badge); they never move the icon.
    property alias overlay: overlayHolder.data

    implicitWidth: size
    implicitHeight: size
    hoverEnabled: true
    focusPolicy: Qt.NoFocus
    padding: 0

    contentItem: Item {
        Text {
            anchors.centerIn: parent
            visible: button.glyph.length > 0
            text: button.glyph
            color: button.enabled ? button.glyphColor : Theme.textDisabled
            font.pixelSize: button.glyphSize
        }
        Item {
            id: holder
            anchors.centerIn: parent
            width: childrenRect.width
            height: childrenRect.height
        }
        Item {
            id: overlayHolder
            anchors.fill: parent
        }
    }
    background: Rectangle {
        radius: width / 2
        color: button.pressed ? Theme.pressedOverlay
             : button.active ? Theme.accentSoft
             : button.hovered && button.enabled ? Theme.hoverOverlay : "transparent"
    }

    ToolTip.visible: hovered && tooltip.length > 0
    ToolTip.delay: 600
    ToolTip.text: tooltip
}
