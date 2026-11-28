import QtQuick

// A window outline with a side panel: collapse or expand the vertical tab sidebar.
Item {
    id: icon
    property color color: Theme.text
    property real size: 16

    implicitWidth: size
    implicitHeight: size

    Rectangle {
        anchors.fill: parent
        anchors.margins: 1
        radius: 3
        color: "transparent"
        border.color: icon.color
        border.width: 1.5
    }
    Rectangle {
        x: 1
        y: 1
        width: icon.size * 0.36
        height: icon.size - 2
        radius: 3
        color: icon.color
        opacity: 0.85
    }
}
