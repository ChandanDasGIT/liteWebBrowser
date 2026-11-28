pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtWebEngine

// The bookmarks bar under the toolbar: the "Bookmarks bar" folder's bookmarks and folders as
// buttons, each with its icon (a folder, or the link's site icon / a page). A bookmark opens in this
// tab (middle click: a new tab); a folder opens its menu; what does not fit goes in the » menu.
// "Other bookmarks" at the right end holds everything not on the bar (imports too). Right-click an
// item to open it in a new tab, edit or delete it. Drag a button to move it along the bar, or onto
// a folder to put it inside.
Rectangle {
    id: bar
    required property TabBarWrap tabs
    property WebEngineView view: null

    // The first item that does not fit, -1 when all do.
    property int firstHidden: -1

    // Dragging a button: the item, where it would land (target, 0 before / 1 inside / 2 after).
    property int dragId: -1
    property int dropTarget: -1
    property int dropWhere: -1
    function dragTo(x) {
        dropTarget = -1
        for (let i = 0; i < items.count; ++i) {
            const item = items.itemAt(i)
            if (!item || item.overflowing) continue
            const left = item.mapToItem(bar, 0, 0).x
            if (x < left || x > left + item.width) continue
            const part = (x - left) / item.width
            let w = item.folder ? (part < 0.25 ? 0 : part > 0.75 ? 2 : 1) : (part < 0.5 ? 0 : 2)
            if (!logic.canDrop(dragId, item.nodeId, w) && w === 1) w = part < 0.5 ? 0 : 2
            if (logic.canDrop(dragId, item.nodeId, w)) {
                dropTarget = item.nodeId
                dropWhere = w
                dropMark.x = w === 2 ? left + item.width : left
                dropMark.width = w === 1 ? item.width : 2
                dropMark.x -= w === 1 ? 0 : 1
            }
            return
        }
    }
    function endDrag() {
        if (dragId >= 0 && dropTarget >= 0) logic.drop(dragId, dropTarget, dropWhere)
        dragId = -1
        dropTarget = -1
    }
    property int menuId: -1

    function openAddress(address, newTab) {
        if (address.length === 0) return
        if (newTab || view === null) tabs.openInBackground(address)
        else view.url = address
    }
    function recount() {
        for (let i = 0; i < items.count; ++i) {
            const item = items.itemAt(i)
            if (item && item.overflowing) {
                firstHidden = i
                return
            }
        }
        firstHidden = -1
    }

    implicitHeight: 32
    color: Theme.toolbarBg

    BookmarksBarWrap { id: logic }

    Text {
        anchors.verticalCenter: parent.verticalCenter
        anchors.left: parent.left
        anchors.leftMargin: 12
        visible: logic.itemCount === 0
        text: qsTr("Bookmarks you put in the \"Bookmarks bar\" folder show here.")
        color: Theme.textMuted
        font.pixelSize: Theme.smallSize + 1
    }

    Item {
        id: area
        anchors.left: parent.left
        anchors.right: more.visible ? more.left : other.visible ? other.left : parent.right
        anchors.leftMargin: 6
        anchors.rightMargin: 4
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        clip: true
        onWidthChanged: Qt.callLater(bar.recount)

        Row {
            anchors.verticalCenter: parent.verticalCenter
            spacing: 2

            Repeater {
                id: items
                model: logic
                onItemAdded: Qt.callLater(bar.recount)
                onItemRemoved: Qt.callLater(bar.recount)

                delegate: Rectangle {
                    id: item
                    required property int index
                    required property int nodeId
                    required property string title
                    required property string address
                    required property bool folder
                    required property string icon

                    readonly property bool overflowing: x + width > area.width
                    onOverflowingChanged: Qt.callLater(bar.recount)

                    width: Math.min(label.implicitWidth, 160) + 18 + itemIcon.width + 6
                    height: 26
                    radius: 6
                    opacity: overflowing ? 0 : 1
                    enabled: !overflowing
                    color: mouse.pressed ? Theme.pressedOverlay
                         : mouse.containsMouse || (itemMenu.opened && bar.menuId === item.nodeId) ? Theme.hoverOverlay
                         : "transparent"

                    Row {
                        anchors.centerIn: parent
                        spacing: 6
                        BookmarkIcon {
                            id: itemIcon
                            anchors.verticalCenter: parent.verticalCenter
                            size: 16
                            folder: item.folder
                            source: item.icon
                        }
                        Text {
                            id: label
                            anchors.verticalCenter: parent.verticalCenter
                            width: Math.min(implicitWidth, 160)
                            text: item.title
                            color: Theme.text
                            font.pixelSize: Theme.smallSize + 1
                            elide: Text.ElideRight
                        }
                    }

                    MouseArea {
                        id: mouse
                        anchors.fill: parent
                        hoverEnabled: true
                        acceptedButtons: Qt.LeftButton | Qt.MiddleButton | Qt.RightButton
                        preventStealing: true
                        property real pressX: 0
                        property bool dragged: false
                        onPressed: (event) => {
                            pressX = event.x
                            dragged = false
                        }
                        onPositionChanged: (event) => {
                            if (!(pressedButtons & Qt.LeftButton)) return
                            if (!dragged && Math.abs(event.x - pressX) > 8) {
                                dragged = true
                                bar.dragId = item.nodeId
                            }
                            if (dragged) bar.dragTo(mapToItem(bar, event.x, event.y).x)
                        }
                        onReleased: if (dragged) bar.endDrag()
                        onClicked: (event) => {
                            if (dragged) return
                            if (event.button === Qt.RightButton) {
                                bar.menuId = item.nodeId
                                itemMenu.popup()
                            } else if (item.folder) {
                                folderMenu.folderId = item.nodeId
                                folderMenu.popup(item, 0, item.height + 4)
                            } else {
                                bar.openAddress(item.address, event.button === Qt.MiddleButton)
                            }
                        }
                    }

                    ToolTip.visible: mouse.containsMouse && !item.folder
                    ToolTip.delay: 600
                    ToolTip.text: item.title + "\n" + item.address
                }
            }
        }
    }

    IconButton {
        id: more
        anchors.right: other.visible ? other.left : parent.right
        anchors.rightMargin: other.visible ? 2 : 6
        anchors.verticalCenter: parent.verticalCenter
        visible: bar.firstHidden >= 0
        size: 26
        glyph: Icons.overflow
        tooltip: qsTr("More bookmarks")
        onClicked: {
            overflowMenu.folderId = -1
            overflowMenu.items = logic.itemsFrom(bar.firstHidden)
            overflowMenu.popup(more, more.width - overflowMenu.width, more.height + 4)
        }
    }

    // Everything not on the bar, as Chrome and Brave have it.
    Rectangle {
        id: other
        anchors.right: parent.right
        anchors.rightMargin: 6
        anchors.verticalCenter: parent.verticalCenter
        visible: logic.otherCount > 0
        width: otherRow.implicitWidth + 18
        height: 26
        radius: 6
        color: otherMouse.pressed ? Theme.pressedOverlay
             : otherMouse.containsMouse || otherMenu.opened ? Theme.hoverOverlay : "transparent"
        Row {
            id: otherRow
            anchors.centerIn: parent
            spacing: 6
            BookmarkIcon { anchors.verticalCenter: parent.verticalCenter; size: 16; folder: true }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Other bookmarks")
                color: Theme.text
                font.pixelSize: Theme.smallSize + 1
            }
        }
        MouseArea {
            id: otherMouse
            anchors.fill: parent
            hoverEnabled: true
            onClicked: {
                otherMenu.folderId = -1
                otherMenu.items = logic.otherItems()
                otherMenu.popup(other, other.width - otherMenu.width, other.height + 4)
            }
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 1
        color: Theme.divider
    }

    // Where a dragged button lands: a line between buttons, or the folder lit up.
    Rectangle {
        id: dropMark
        visible: bar.dragId >= 0 && bar.dropTarget >= 0
        y: 3
        height: bar.height - 6
        radius: bar.dropWhere === 1 ? 6 : 1
        color: bar.dropWhere === 1 ? "transparent" : Theme.accent
        border.color: Theme.accent
        border.width: bar.dropWhere === 1 ? 2 : 0
        z: 3
    }

    BarFolderMenu {
        id: folderMenu
        logic: logic
        onOpenRequested: (address, newTab) => bar.openAddress(address, newTab)
    }
    BarFolderMenu {
        id: overflowMenu
        logic: logic
        onOpenRequested: (address, newTab) => bar.openAddress(address, newTab)
    }
    BarFolderMenu {
        id: otherMenu
        logic: logic
        onOpenRequested: (address, newTab) => bar.openAddress(address, newTab)
    }

    ThemedMenu {
        id: itemMenu
        width: 200
        MenuEntry {
            text: qsTr("Open in new tab")
            enabled: !logic.isFolder(bar.menuId)
            onTriggered: bar.openAddress(logic.urlOf(bar.menuId), true)
        }
        MenuEntry { text: qsTr("Edit…"); onTriggered: editBox.edit(bar.menuId) }
        MenuSeparator {}
        MenuEntry { text: qsTr("Delete"); onTriggered: logic.remove(bar.menuId) }
    }

    // Renames an item, changes a bookmark's address, and moves it to another folder.
    Popup {
        id: editBox
        property int nodeId: -1
        property bool folder: false
        function edit(id) {
            nodeId = id
            folder = logic.isFolder(id)
            nameField.text = logic.titleOf(id)
            addressField.text = logic.urlOf(id)
            editChooser.load(editChooser.parentOf(id), folder ? id : -1)
            error.text = ""
            open()
            nameField.forceActiveFocus()
        }
        function save() {
            if (logic.edit(nodeId, nameField.text, addressField.text) && editChooser.moveItem(nodeId)) close()
            else error.text = nameField.text.trim().length === 0 ? qsTr("Enter a name.") : qsTr("Enter an address, like example.com.")
        }
        anchors.centerIn: Overlay.overlay
        width: 420
        modal: true
        focus: true
        padding: 20
        background: Rectangle {
            radius: Theme.panelRadius
            color: Theme.panelBg
            border.color: Theme.panelBorder
        }
        ColumnLayout {
            anchors.fill: parent
            spacing: 10
            Text {
                text: editBox.folder ? qsTr("Rename folder") : qsTr("Edit bookmark")
                color: Theme.text
                font.pixelSize: Theme.titleSize
                font.bold: true
            }
            Text { text: qsTr("Name"); color: Theme.text; font.pixelSize: Theme.bodySize }
            TextField { id: nameField; Layout.fillWidth: true; selectByMouse: true; onAccepted: editBox.save() }
            Text { visible: !editBox.folder; text: qsTr("Address"); color: Theme.text; font.pixelSize: Theme.bodySize }
            TextField {
                id: addressField
                Layout.fillWidth: true
                visible: !editBox.folder
                selectByMouse: true
                onAccepted: editBox.save()
            }
            Text { text: qsTr("Folder"); color: Theme.text; font.pixelSize: Theme.bodySize }
            FolderChooser {
                id: editChooser
                Layout.fillWidth: true
            }
            Text {
                id: error
                visible: text.length > 0
                color: Theme.danger
                font.pixelSize: Theme.smallSize + 1
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                spacing: 8
                Button { text: qsTr("Cancel"); onClicked: editBox.close() }
                Button { text: qsTr("Save"); onClicked: editBox.save() }
            }
        }
    }
}
