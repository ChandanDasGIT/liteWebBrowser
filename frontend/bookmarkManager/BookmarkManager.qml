pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The bookmark manager, shown in its own tab (browser://bookmarks): search, folders that open and
// close, editing, and import / export of the bookmarks file other browsers use.
Rectangle {
    id: manager
    required property TabBarWrap tabs

    color: Theme.panelBg

    BookmarkManagerWrap { id: logic }

    // The row whose menu is open.
    property int menuId: -1
    readonly property bool menuOpen: bookmarkMenu.opened || folderMenu.opened

    function showMenu(id, folder, item, x, y) {
        menuId = id
        const menu = folder ? folderMenu : bookmarkMenu
        if (item) menu.popup(item, x, y)
        else menu.popup()
    }

    function openBookmark(address) { if (address.length > 0) tabs.newTab(address) }

    ColumnLayout {
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.topMargin: 24
        anchors.bottomMargin: 16
        width: Math.min(900, parent.width - 32)
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: qsTr("Bookmarks")
                color: Theme.text
                font.pixelSize: Theme.titleSize + 2
                font.bold: true
            }
            Item { Layout.fillWidth: true }
            TextField {
                id: search
                Layout.preferredWidth: 240
                placeholderText: qsTr("Search bookmarks")
                selectByMouse: true
                onTextChanged: logic.search = text
                Keys.onEscapePressed: text = ""
            }
            Button { text: qsTr("Add bookmark…"); onClicked: editor.addBookmark(logic.rootId) }
            Button { text: qsTr("New folder…"); onClicked: editor.addFolder(logic.rootId) }
            Button { text: qsTr("Import…"); onClicked: picker.openPicker(false) }
            Button { text: qsTr("Export…"); onClicked: picker.openPicker(true) }
        }

        Text {
            Layout.fillWidth: true
            text: logic.search.length > 0 ? (logic.rowCount === 1 ? qsTr("1 match") : qsTr("%1 matches").arg(logic.rowCount))
                                         : (logic.bookmarkCount === 1 ? qsTr("1 bookmark") : qsTr("%1 bookmarks").arg(logic.bookmarkCount))
            color: Theme.textMuted
            font.pixelSize: Theme.smallSize + 1
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Theme.toolbarBg
            radius: Theme.panelRadius
            clip: true

            Text {
                anchors.centerIn: parent
                width: parent.width - 48
                visible: logic.rowCount === 0
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: logic.search.length > 0 ? qsTr("No bookmarks match \"%1\".").arg(logic.search)
                                             : qsTr("No bookmarks yet. Use the star in the address bar (Ctrl+D), or import a bookmarks file from another browser.")
                color: Theme.textMuted
                font.pixelSize: Theme.bodySize + 1
            }

            ListView {
                id: list
                anchors.fill: parent
                anchors.margins: 6
                model: logic
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}

                delegate: Rectangle {
                    id: row
                    required property int nodeId
                    required property string title
                    required property string address
                    required property bool folder
                    required property int depth
                    required property bool expanded
                    required property bool empty
                    required property string place
                    required property string icon

                    width: ListView.view.width
                    height: place.length > 0 ? 46 : 36
                    radius: 6
                    color: rowMouse.containsMouse || (manager.menuOpen && manager.menuId === nodeId) ? Theme.hoverOverlay : "transparent"

                    // The left button goes through the dragger (a click comes back here).
                    function leftClicked(point) {
                        const p = moreButton.mapFromItem(row, point.x, point.y)
                        if (moreButton.opacity > 0 && p.x >= 0 && p.y >= 0 && p.x <= moreButton.width && p.y <= moreButton.height)
                            moreButton.clicked()
                        else if (row.folder)
                            logic.toggleExpanded(row.nodeId)
                        else
                            manager.openBookmark(row.address)
                    }
                    MouseArea {
                        id: rowMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        acceptedButtons: Qt.RightButton | Qt.MiddleButton
                        onClicked: (mouse) => {
                            if (mouse.button === Qt.RightButton) manager.showMenu(row.nodeId, row.folder, null, 0, 0)
                            else if (!row.folder) manager.openBookmark(row.address)
                        }
                    }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 10 + row.depth * 22
                        anchors.rightMargin: 6
                        spacing: 10

                        Text {
                            Layout.preferredWidth: 12
                            horizontalAlignment: Text.AlignHCenter
                            text: row.folder ? (row.expanded ? Icons.folderOpen : Icons.folderClosed) : ""
                            color: Theme.textMuted
                            font.pixelSize: Theme.bodySize + 1
                        }
                        BookmarkIcon {
                            size: 16
                            folder: row.folder
                            source: row.icon
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 1
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 12
                                Text {
                                    Layout.fillWidth: row.folder
                                    Layout.maximumWidth: row.folder ? -1 : implicitWidth
                                    text: row.title
                                    color: Theme.text
                                    font.pixelSize: Theme.bodySize + 1
                                    font.bold: row.folder
                                    elide: Text.ElideRight
                                }
                                Text {
                                    Layout.fillWidth: true
                                    visible: !row.folder
                                    text: row.address
                                    color: Theme.textMuted
                                    font.pixelSize: Theme.smallSize + 1
                                    elide: Text.ElideMiddle
                                }
                                Text {
                                    visible: row.folder && row.empty
                                    text: qsTr("empty")
                                    color: Theme.textMuted
                                    font.pixelSize: Theme.smallSize + 1
                                }
                            }
                            Text {
                                Layout.fillWidth: true
                                visible: row.place.length > 0
                                text: row.place
                                color: Theme.textMuted
                                font.pixelSize: Theme.smallSize
                                elide: Text.ElideLeft
                            }
                        }
                        IconButton {
                            id: moreButton
                            size: 28
                            glyph: Icons.more
                            tooltip: qsTr("More")
                            opacity: rowMouse.containsMouse || hovered || (manager.menuOpen && manager.menuId === row.nodeId) ? 1 : 0
                            onClicked: manager.showMenu(row.nodeId, row.folder, moreButton, moreButton.width - 230, moreButton.height)
                        }
                    }
                }
            }
        }
    }

    ThemedMenu {
        id: bookmarkMenu
        width: 230
        MenuEntry { text: qsTr("Open in new tab"); onTriggered: manager.openBookmark(logic.urlOf(manager.menuId)) }
        MenuEntry { text: qsTr("Edit…"); onTriggered: editor.edit(manager.menuId) }
        MenuSeparator {}
        MenuEntry { text: qsTr("Move up"); onTriggered: logic.moveUp(manager.menuId) }
        MenuEntry { text: qsTr("Move down"); onTriggered: logic.moveDown(manager.menuId) }
        MenuSeparator {}
        MenuEntry { text: qsTr("Delete"); onTriggered: logic.remove(manager.menuId) }
    }
    ThemedMenu {
        id: folderMenu
        width: 230
        MenuEntry { text: qsTr("Add bookmark here…"); onTriggered: editor.addBookmark(manager.menuId) }
        MenuEntry { text: qsTr("New folder here…"); onTriggered: editor.addFolder(manager.menuId) }
        // The "Bookmarks bar" folder stays where it is, under its name.
        MenuEntry { text: qsTr("Rename or move…"); enabled: !logic.isBar(manager.menuId); onTriggered: editor.edit(manager.menuId) }
        MenuSeparator {}
        MenuEntry { text: qsTr("Move up"); enabled: !logic.isBar(manager.menuId); onTriggered: logic.moveUp(manager.menuId) }
        MenuEntry { text: qsTr("Move down"); enabled: !logic.isBar(manager.menuId); onTriggered: logic.moveDown(manager.menuId) }
        MenuSeparator {}
        MenuEntry { text: qsTr("Delete"); enabled: !logic.isBar(manager.menuId); onTriggered: confirm.ask(manager.menuId) }
    }

    // Drag a row to move it: between rows, or onto a folder.
    TreeDragger {
        parent: list
        list: list
        model: logic
        indentBase: 32
        indentStep: 22
    }

    BookmarkEditor {
        id: editor
        logic: logic
    }

    FilePicker {
        id: picker
        importTitle: qsTr("Import bookmarks")
        exportTitle: qsTr("Export bookmarks")
        importHint: qsTr("Pick a bookmarks .html file exported from another browser.")
        defaultName: "bookmarks.html"
        nameFilters: ["*.html", "*.htm"]
        onFileConfirmed: (path, save) => NotifierWrap.show(save ? logic.exportFile(path) : logic.importFile(path))
    }

    // Deleting a folder takes everything in it, so it asks first.
    Popup {
        id: confirm
        property int folderId: -1
        function ask(id) {
            folderId = id
            open()
        }
        anchors.centerIn: Overlay.overlay
        width: 380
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
            spacing: 16
            Text {
                Layout.fillWidth: true
                text: qsTr("Delete the folder \"%1\" and everything in it?").arg(logic.titleOf(confirm.folderId))
                color: Theme.text
                font.pixelSize: Theme.bodySize + 1
                wrapMode: Text.WordWrap
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                spacing: 8
                Button { text: qsTr("Cancel"); onClicked: confirm.close() }
                Button {
                    text: qsTr("Delete")
                    onClicked: {
                        logic.remove(confirm.folderId)
                        confirm.close()
                    }
                }
            }
        }
    }
}
