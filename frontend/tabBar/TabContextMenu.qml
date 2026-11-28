import QtQuick
import QtQuick.Controls

// The right-click menu of a tab, shared by the horizontal strip and the vertical sidebar.
ThemedMenu {
    id: tabMenu
    required property TabBarWrap tabs
    signal newTabRequested()

    property int tabId: -1
    property bool tabPinned: false
    property bool tabMuted: false

    function show(item, position, id, pinned, muted) {
        tabId = id
        tabPinned = pinned
        tabMuted = muted
        popup(item, position)
    }

    MenuEntry { text: qsTr("New tab"); hint: "Ctrl+T"; onTriggered: tabMenu.newTabRequested() }
    MenuSeparator {}
    MenuEntry { text: qsTr("Reload"); onTriggered: tabMenu.tabs.reloadTab(tabMenu.tabId) }
    MenuEntry { text: qsTr("Duplicate"); onTriggered: tabMenu.tabs.duplicateTab(tabMenu.tabId) }
    MenuEntry {
        text: tabMenu.tabPinned ? qsTr("Unpin tab") : qsTr("Pin tab")
        onTriggered: tabMenu.tabs.setTabPinned(tabMenu.tabId, !tabMenu.tabPinned)
    }
    MenuEntry {
        text: tabMenu.tabMuted ? qsTr("Unmute site") : qsTr("Mute site")
        onTriggered: tabMenu.tabs.toggleTabMuted(tabMenu.tabId)
    }
    MenuSeparator {}
    MenuEntry { text: qsTr("Close tab"); hint: "Ctrl+W"; onTriggered: tabMenu.tabs.closeTab(tabMenu.tabId) }
    MenuEntry { text: qsTr("Close other tabs"); onTriggered: tabMenu.tabs.closeOtherTabs(tabMenu.tabId) }
    MenuEntry { text: qsTr("Close tabs to the right"); onTriggered: tabMenu.tabs.closeTabsToRight(tabMenu.tabId) }
    MenuSeparator {}
    MenuEntry {
        text: qsTr("Reopen closed tab")
        hint: "Ctrl+Shift+T"
        enabled: tabMenu.tabs.canReopen
        onTriggered: tabMenu.tabs.reopenClosedTab()
    }
}
