pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtWebEngine

// The vertical tab sidebar (Settings > Appearance, or the main menu). Expanded it shows titles;
// collapsed it shows icons only and, if Settings allow, slides open over the page on hover.
// Drag its right edge to change the width. With bookmarks set to the sidebar it has two views,
// Tabs and Bookmarks, switched at its top (or with Ctrl+Shift+B).
Item {
    id: sidebar
    required property TabBarWrap tabs
    property WebEngineView view: null
    signal newTabRequested()

    // The Bookmarks view instead of the tabs (only while bookmarks live in the sidebar).
    property bool showingBookmarks: false
    readonly property bool bookmarksHere: AppSettingsWrap.bookmarksInSidebar
    onBookmarksHereChanged: if (!bookmarksHere) showingBookmarks = false

    readonly property bool collapsed: AppSettingsWrap.verticalTabsCollapsed
    readonly property bool open: !collapsed || hoverOpen
    property bool hoverOpen: false

    implicitWidth: collapsed ? Theme.sidebarCollapsedWidth : AppSettingsWrap.verticalTabsWidth
    z: 2

    // Opens after a short rest on it, so passing the mouse over it does nothing.
    Timer {
        id: openTimer
        interval: 300
        onTriggered: sidebar.hoverOpen = sidebar.collapsed && AppSettingsWrap.verticalTabsHoverExpand
    }

    Rectangle {
        id: panel
        width: sidebar.open ? AppSettingsWrap.verticalTabsWidth : Theme.sidebarCollapsedWidth
        height: parent.height
        color: Theme.tabStripBg
        Behavior on width { NumberAnimation { duration: 140; easing.type: Easing.OutCubic } }

        HoverHandler {
            onHoveredChanged: {
                if (hovered) {
                    openTimer.restart()
                } else {
                    openTimer.stop()
                    sidebar.hoverOpen = false
                }
            }
        }

        // The edge line; a shadow while it floats over the page.
        Rectangle {
            anchors.right: parent.right
            width: 1
            height: parent.height
            color: Theme.divider
        }
        Rectangle {
            visible: sidebar.hoverOpen
            anchors.left: parent.right
            width: 10
            height: parent.height
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0; color: Theme.shadow }
                GradientStop { position: 1; color: "transparent" }
            }
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.topMargin: 6
            anchors.bottomMargin: 6
            spacing: 4

            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 11
                Layout.rightMargin: 8
                spacing: 4

                IconButton {
                    tooltip: sidebar.collapsed ? qsTr("Expand sidebar") : qsTr("Collapse sidebar")
                    onClicked: AppSettingsWrap.verticalTabsCollapsed = !sidebar.collapsed
                    SidebarIcon {}
                }
                Item { Layout.fillWidth: true }
                IconButton {
                    visible: sidebar.open && !sidebar.showingBookmarks
                    glyph: Icons.plus
                    glyphSize: 18
                    tooltip: qsTr("New tab (Ctrl+T)")
                    onClicked: sidebar.newTabRequested()
                }
            }

            // Tabs | Bookmarks.
            RowLayout {
                visible: sidebar.bookmarksHere && sidebar.open
                Layout.fillWidth: true
                Layout.leftMargin: 8
                Layout.rightMargin: 8
                spacing: 4
                Repeater {
                    model: [qsTr("Tabs"), qsTr("Bookmarks")]
                    delegate: Rectangle {
                        id: viewButton
                        required property int index
                        required property string modelData
                        readonly property bool chosen: sidebar.showingBookmarks === (index === 1)
                        Layout.fillWidth: true
                        height: 28
                        radius: Theme.tabRadius
                        color: chosen ? Theme.tabActiveBg : viewMouse.containsMouse ? Theme.tabHoverBg : "transparent"
                        Text {
                            anchors.centerIn: parent
                            text: viewButton.modelData
                            color: viewButton.chosen ? Theme.text : Theme.textMuted
                            font.pixelSize: Theme.bodySize
                            font.bold: viewButton.chosen
                        }
                        MouseArea {
                            id: viewMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: sidebar.showingBookmarks = viewButton.index === 1
                        }
                    }
                }
            }
            // Collapsed: one button that switches between the two.
            IconButton {
                visible: sidebar.bookmarksHere && !sidebar.open
                Layout.alignment: Qt.AlignHCenter
                tooltip: sidebar.showingBookmarks ? qsTr("Tabs") : qsTr("Bookmarks")
                glyph: sidebar.showingBookmarks ? Icons.page : Icons.star
                active: sidebar.showingBookmarks
                onClicked: sidebar.showingBookmarks = !sidebar.showingBookmarks
            }

            BookmarksPanel {
                visible: sidebar.showingBookmarks
                Layout.fillWidth: true
                Layout.fillHeight: true
                tabs: sidebar.tabs
                view: sidebar.view
                compact: !sidebar.open
            }

            ListView {
                id: list
                visible: !sidebar.showingBookmarks
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                model: sidebar.tabs

                displaced: Transition { NumberAnimation { property: "y"; duration: 120; easing.type: Easing.OutCubic } }
                move: Transition { NumberAnimation { property: "y"; duration: 120; easing.type: Easing.OutCubic } }

                // A line between the pinned tabs and the rest.
                section.property: "tabPinned"
                section.delegate: Item {
                    required property string section
                    width: list.width
                    height: section === "false" && sidebar.tabs.pinnedCount > 0 ? 9 : 0
                    Rectangle {
                        visible: parent.height > 0
                        anchors.centerIn: parent
                        width: parent.width - 24
                        height: 1
                        color: Theme.divider
                    }
                }

                delegate: VerticalTabItem {
                    width: list.width
                    height: Theme.verticalTabHeight
                    compact: !sidebar.open
                    dragSpace: list.contentItem
                    onActivateRequested: sidebar.tabs.activateTab(tabId)
                    onCloseRequested: sidebar.tabs.closeTab(tabId)
                    onMuteToggled: sidebar.tabs.toggleTabMuted(tabId)
                    onDragMoved: (position) => sidebar.tabs.moveTab(index, list.indexAt(width / 2, position.y))
                    onMenuRequested: (position) => menu.show(this, position, tabId, tabPinned, tabMuted)
                }

                footer: Item {
                    width: list.width
                    height: Theme.verticalTabHeight
                    Rectangle {
                        anchors.fill: parent
                        anchors.leftMargin: 6
                        anchors.rightMargin: 6
                        anchors.topMargin: 1
                        anchors.bottomMargin: 1
                        radius: Theme.tabRadius
                        color: newTabMouse.containsMouse ? Theme.tabHoverBg : "transparent"
                    }
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: sidebar.open ? 16 : 0
                        spacing: 9
                        Item { visible: !sidebar.open; Layout.fillWidth: true }
                        Text {
                            Layout.preferredWidth: Theme.iconSize
                            horizontalAlignment: Text.AlignHCenter
                            text: Icons.plus
                            color: Theme.textMuted
                            font.pixelSize: 17
                        }
                        Text {
                            visible: sidebar.open
                            Layout.fillWidth: true
                            text: qsTr("New tab")
                            color: Theme.textMuted
                            font.pixelSize: Theme.bodySize
                        }
                        Item { visible: !sidebar.open; Layout.fillWidth: true }
                    }
                    MouseArea {
                        id: newTabMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: sidebar.newTabRequested()
                    }
                }
            }
        }

        // Drag handle on the right edge (only while the sidebar is open for good).
        MouseArea {
            visible: !sidebar.collapsed
            anchors.right: parent.right
            anchors.rightMargin: -3
            width: 7
            height: parent.height
            cursorShape: Qt.SizeHorCursor
            onPositionChanged: (event) => {
                if (pressed) AppSettingsWrap.verticalTabsWidth = mapToItem(sidebar, event.x, 0).x
            }
        }
    }

    TabContextMenu {
        id: menu
        tabs: sidebar.tabs
        onNewTabRequested: sidebar.newTabRequested()
    }
}
