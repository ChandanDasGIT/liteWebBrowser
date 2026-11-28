import QtQuick
import QtQuick.Controls
import QtQuick.Window

// The menu a folder on the bookmarks bar opens (and the » and "Other bookmarks" menus): links and
// folders with their icons, a folder's own items built only when that submenu opens. As wide as its
// longest name allows (longer names end in "…" and show in full on hover), never taller than the
// window: it scrolls, with a scroll bar.
ThemedMenu {
    id: menu
    required property BookmarksBarWrap logic
    // The folder to show, or -1 to show "items" instead.
    property int folderId: -1
    property var items: []
    signal openRequested(string address, bool newTab)

    // Fills a menu with a list of items, makes it fit, and remembers what it made to clear it later.
    function fill(target, list) {
        clear(target)
        if (list.length === 0) {
            const empty = emptyEntry.createObject(null)
            target.made.push(empty)
            target.addItem(empty)
        }
        for (const item of list) {
            if (item.folder) {
                const sub = subMenu.createObject(null, { title: item.title, folderId: item.id })
                target.made.push(sub)
                target.addMenu(sub)
            } else {
                const entry = bookmarkEntry.createObject(null, {
                    text: item.title, address: item.address, iconSource: item.icon,
                    tip: item.title + "\n" + item.address })
                target.made.push(entry)
                target.addItem(entry)
            }
        }
        fit(target)
    }
    function clear(target) {
        while (target.count > 0) target.takeItem(0)
        for (const object of target.made) object.destroy()
        target.made = []
    }
    // As wide as the longest entry, between 240 px and 480 px (or the window).
    function fit(target) {
        let widest = 0
        for (let i = 0; i < target.count; ++i) {
            const item = target.itemAt(i)
            if (item) widest = Math.max(widest, item.implicitWidth)
        }
        const room = target.parent && target.parent.Window.window ? target.parent.Window.window.width - 40 : 480
        target.width = Math.max(240, Math.min(widest + 4, Math.min(480, room)))
    }

    property var made: []
    delegate: folderDelegate
    // Qt's own menu list, with a scroll bar that shows whenever the menu is too tall for the window.
    contentItem: ListView {
        implicitHeight: contentHeight
        model: menu.contentModel
        interactive: Window.window ? contentHeight + menu.topPadding + menu.bottomPadding > menu.height : false
        clip: true
        currentIndex: menu.currentIndex
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar { policy: parent && parent.contentHeight > parent.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff }
    }
    onAboutToShow: fill(menu, folderId >= 0 ? logic.childrenOf(folderId) : items)

    Component {
        id: folderDelegate
        MenuEntry { showBookmarkIcon: true; folderIcon: true }
    }
    Component {
        id: bookmarkEntry
        MenuEntry {
            property string address
            showBookmarkIcon: true
            onTriggered: menu.openRequested(address, false)
        }
    }
    Component {
        id: subMenu
        ThemedMenu {
            id: sub
            property int folderId: -1
            property var made: []
            delegate: folderDelegate
            contentItem: ListView {
                implicitHeight: contentHeight
                model: sub.contentModel
                interactive: Window.window ? contentHeight + sub.topPadding + sub.bottomPadding > sub.height : false
                clip: true
                currentIndex: sub.currentIndex
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar { policy: parent && parent.contentHeight > parent.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff }
            }
            // Its items are made when it opens, not with its parent.
            onAboutToShow: menu.fill(sub, menu.logic.childrenOf(folderId))
        }
    }
    Component {
        id: emptyEntry
        MenuEntry { text: qsTr("(empty)"); enabled: false }
    }
}
