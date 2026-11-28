import QtQuick
import QtQuick.Layouts

// One tab in the horizontal strip: favicon (or spinner), title, speaker, close button.
// Pinned tabs show only their icon. Middle click closes; dragging sideways reorders.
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
    // Drag positions are reported in this item's coordinates (the list's content item).
    property Item dragSpace: null

    signal activateRequested()
    signal closeRequested()
    signal muteToggled()
    signal menuRequested(point position)
    signal dragMoved(point position)

    readonly property bool showClose: !tabPinned && (tabActive || mouse.containsMouse || width > 110)

    Rectangle {
        anchors.fill: parent
        anchors.bottomMargin: -Theme.tabRadius        // square bottom corners, joined to the toolbar
        radius: Theme.tabRadius
        color: tab.tabActive ? Theme.tabActiveBg : mouse.containsMouse ? Theme.tabHoverBg : "transparent"
    }

    // A thin line between two inactive tabs.
    Rectangle {
        visible: !tab.tabActive && !mouse.containsMouse
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        width: 1
        height: parent.height * 0.45
        color: Theme.tabSeparator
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
        anchors.leftMargin: tab.tabPinned ? 0 : 10
        anchors.rightMargin: tab.tabPinned ? 0 : 4
        spacing: 6

        Item { visible: tab.tabPinned; Layout.fillWidth: true }

        TabIcon {
            source: tab.tabIcon
            loading: tab.tabLoading
        }

        Text {
            visible: !tab.tabPinned
            Layout.fillWidth: true
            text: tab.tabTitle
            color: tab.tabActive ? Theme.text : Theme.textMuted
            font.pixelSize: Theme.bodySize - 1
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
        }

        IconButton {
            visible: tab.tabAudible || tab.tabMuted
            size: 20
            tooltip: tab.tabMuted ? qsTr("Unmute site") : qsTr("Mute site")
            onClicked: tab.muteToggled()
            SpeakerIcon { muted: tab.tabMuted; color: tab.tabMuted ? Theme.textMuted : Theme.text }
        }

        IconButton {
            visible: tab.showClose
            size: 20
            glyphSize: 15
            glyph: Icons.close
            tooltip: qsTr("Close tab")
            onClicked: tab.closeRequested()
        }

        Item { visible: tab.tabPinned; Layout.fillWidth: true }
    }
}
