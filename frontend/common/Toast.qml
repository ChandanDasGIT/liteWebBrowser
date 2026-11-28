import QtQuick

// A short message at the bottom of the window for NotifierWrap.show(...) (downloads, mpv, ...).
Rectangle {
    id: toast
    property string text: ""

    function show(message) {
        text = message
        opacity = 1
        hideTimer.restart()
    }

    implicitWidth: Math.min(label.implicitWidth + 32, 560)
    implicitHeight: label.implicitHeight + 18
    radius: height / 2
    color: Theme.panelBg
    border.color: Theme.panelBorder
    opacity: 0
    visible: opacity > 0
    Behavior on opacity { NumberAnimation { duration: 180 } }

    Text {
        id: label
        anchors.centerIn: parent
        width: Math.min(implicitWidth, 528)
        text: toast.text
        color: Theme.text
        font.pixelSize: Theme.bodySize
        elide: Text.ElideMiddle
    }

    Timer {
        id: hideTimer
        interval: 3500
        onTriggered: toast.opacity = 0
    }

    Connections {
        target: NotifierWrap
        function onMessage(text) { toast.show(text) }
    }
}
