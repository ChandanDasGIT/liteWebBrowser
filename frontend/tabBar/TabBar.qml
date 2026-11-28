pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

// The horizontal tab strip above the toolbar (the default layout). Tabs shrink evenly as more
// open; pinned tabs stay small at the left. Double click on the empty strip opens a new tab.
Rectangle {
    id: strip
    required property TabBarWrap tabs
    signal newTabRequested()

    implicitHeight: Theme.tabStripHeight
    color: Theme.tabStripBg

    MouseArea {
        anchors.fill: parent
        onDoubleClicked: strip.newTabRequested()
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 6
        anchors.rightMargin: 6
        anchors.topMargin: 5
        spacing: 2

        ListView {
            id: list
            Layout.fillHeight: true
            Layout.preferredWidth: Math.min(contentWidth, room)
            orientation: ListView.Horizontal
            interactive: false
            clip: true
            model: strip.tabs

            readonly property real room: strip.width - newTab.width - 24
            // Every unpinned tab gets an equal share of what pinned tabs leave, within the theme's limits.
            readonly property real tabWidth: Math.max(Theme.tabMinWidth, Math.min(Theme.tabMaxWidth,
                (room - strip.tabs.pinnedCount * Theme.pinnedTabWidth) / Math.max(1, count - strip.tabs.pinnedCount)))

            displaced: Transition { NumberAnimation { property: "x"; duration: 120; easing.type: Easing.OutCubic } }
            move: Transition { NumberAnimation { property: "x"; duration: 120; easing.type: Easing.OutCubic } }

            delegate: TabItem {
                width: tabPinned ? Theme.pinnedTabWidth : list.tabWidth
                height: list.height
                dragSpace: list.contentItem
                onActivateRequested: strip.tabs.activateTab(tabId)
                onCloseRequested: strip.tabs.closeTab(tabId)
                onMuteToggled: strip.tabs.toggleTabMuted(tabId)
                onDragMoved: (position) => strip.tabs.moveTab(index, list.indexAt(position.x, height / 2))
                onMenuRequested: (position) => menu.show(this, position, tabId, tabPinned, tabMuted)
            }
        }

        IconButton {
            id: newTab
            Layout.alignment: Qt.AlignVCenter
            size: 28
            glyph: Icons.plus
            glyphSize: 18
            tooltip: qsTr("New tab (Ctrl+T)")
            onClicked: strip.newTabRequested()
        }

        Item { Layout.fillWidth: true }
    }

    TabContextMenu {
        id: menu
        tabs: strip.tabs
        onNewTabRequested: strip.newTabRequested()
    }
}
