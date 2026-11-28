import QtQuick
import QtQuick.Layouts

// One tab in the vertical sidebar. Compact (icon only) while the sidebar is collapsed.
// Middle click closes; dragging up or down reorders.
Item {
    id: tab
    required property int index
    required property int tabId
    required property string tabTitle
    required property url tabIcon
    required property bool tabLoading
    required property bool tabActive
    required property bool tabPinned
    required property bool tabAudible
    required property bool tabMuted
    property bool compact: false
    property Item dragSpace: null

    signal activateRequested()
    signal closeRequested()
    signal muteToggled()
    signal menuRequested(point position)
    signal dragMoved(point position)

    Rectangle {
        anchors.fill: parent
        anchors.leftMargin: 6
        anchors.rightMargin: 6
        anchors.topMargin: 1
        anchors.bottomMargin: 1
        radius: Theme.tabRadius
        color: tab.tabActive ? Theme.tabActiveBg : mouse.containsMouse ? Theme.tabHoverBg : "transparent"
        border.color: tab.tabActive ? Theme.panelBorder : "transparent"
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.MiddleButton | Qt.RightButton
        onPressed: (event) => {
            if (event.button === Qt.LeftButton) tab.activateRequested()
            else if (event.button === Qt.RightButton) tab.menuRequested(Qt.point(event.x, event.y))
        }
        onClicked: (event) => { if (event.button === Qt.MiddleButton) tab.closeRequested() }
        onPositionChanged: (event) => {
            if (pressed && tab.dragSpace !== null) tab.dragMoved(mapToItem(tab.dragSpace, event.x, event.y))
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: tab.compact ? 0 : 16
        anchors.rightMargin: 10
        spacing: 9

        Item { visible: tab.compact; Layout.fillWidth: true }

        TabIcon {
            source: tab.tabIcon
            loading: tab.tabLoading
        }

        Text {
            visible: !tab.compact
            Layout.fillWidth: true
            text: tab.tabTitle
            color: tab.tabActive ? Theme.text : Theme.textMuted
            font.pixelSize: Theme.bodySize
            elide: Text.ElideRight
        }

        IconButton {
            visible: !tab.compact && (tab.tabAudible || tab.tabMuted)
            size: 20
            tooltip: tab.tabMuted ? qsTr("Unmute site") : qsTr("Mute site")
            onClicked: tab.muteToggled()
            SpeakerIcon { muted: tab.tabMuted; color: tab.tabMuted ? Theme.textMuted : Theme.text }
        }

        IconButton {
            visible: !tab.compact && !tab.tabPinned && (tab.tabActive || mouse.containsMouse)
            size: 20
            glyphSize: 15
            glyph: Icons.close
            tooltip: qsTr("Close tab")
            onClicked: tab.closeRequested()
        }

        Item { visible: tab.compact; Layout.fillWidth: true }
    }
}
