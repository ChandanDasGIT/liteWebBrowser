import QtQuick
import QtQuick.Controls

// A tab's favicon, a spinner while it loads, or a plain page mark. Used by both tab layouts.
Item {
    id: icon
    property url source
    property bool loading: false

    implicitWidth: Theme.iconSize
    implicitHeight: Theme.iconSize

    BusyIndicator {
        anchors.fill: parent
        visible: icon.loading
        running: visible
        padding: 0
    }
    Image {
        id: favicon
        anchors.fill: parent
        visible: !icon.loading && status === Image.Ready
        source: icon.source
        sourceSize: Qt.size(Theme.iconSize * 2, Theme.iconSize * 2)
        fillMode: Image.PreserveAspectFit
        smooth: true
        asynchronous: true
    }
    Text {
        anchors.centerIn: parent
        visible: !icon.loading && favicon.status !== Image.Ready
        text: Icons.page
        color: Theme.textMuted
        font.pixelSize: Theme.iconSize - 4
    }
}
