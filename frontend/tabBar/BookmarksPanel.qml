pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtWebEngine

// The bookmarks in the vertical tab sidebar (Settings > Appearance > Bookmarks): every bookmark as a
// tree with folder and link icons, folders open and close, and a search. A bookmark opens in this
// tab (middle click: a new tab); right-click for open in new tab, edit and delete; drag to move.
// Compact (the sidebar collapsed to icons) it shows the icons only.
Item {
    id: panel
    required property TabBarWrap tabs
    property WebEngineView view: null
    property bool compact: false

    property int menuId: -1

    function openAddress(address, newTab) {
        if (address.length === 0) return
        if (newTab || view === null) tabs.openInBackground(address)
        else view.url = address
    }

    BookmarkTreeWrap {
        id: tree
        search: searchField.text
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 6

        TextField {
            id: searchField
            Layout.fillWidth: true
            Layout.leftMargin: 8
            Layout.rightMargin: 8
            visible: !panel.compact
            placeholderText: qsTr("Search bookmarks")
            selectByMouse: true
            Keys.onEscapePressed: text = ""
        }

        Text {
            Layout.fillWidth: true
            Layout.leftMargin: 14
            Layout.rightMargin: 8
            visible: !panel.compact && tree.rowCount === 0
            text: searchField.text.length > 0 ? qsTr("Nothing matches.") : qsTr("No bookmarks yet.")
            color: Theme.textMuted
            font.pixelSize: Theme.bodySize
            wrapMode: Text.WordWrap
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: tree
            ScrollBar.vertical: ScrollBar { policy: list.contentHeight > list.height ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff }

            delegate: Rectangle {
                id: row
                required property int nodeId
                required property string title
                required property string address
                required property bool folder
                required property int depth
                required property bool expanded
                required property string place
                required property string icon

                width: ListView.view.width
                height: !panel.compact && place.length > 0 ? 42 : 30
                color: "transparent"

                Rectangle {
                    anchors.fill: parent
                    anchors.leftMargin: 6
                    anchors.rightMargin: 6
                    radius: Theme.tabRadius
                    color: rowMouse.pressed ? Theme.pressedOverlay
                         : rowMouse.containsMouse || (rowMenu.opened && panel.menuId === row.nodeId) ? Theme.tabHoverBg
                         : "transparent"
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: panel.compact ? 0 : 12 + row.depth * 14
                    anchors.rightMargin: 10
                    spacing: 6
                    Item { visible: panel.compact; Layout.fillWidth: true }
                    Text {
                        visible: !panel.compact
                        Layout.preferredWidth: 10
                        horizontalAlignment: Text.AlignHCenter
                        text: row.folder ? (row.expanded ? Icons.folderOpen : Icons.folderClosed) : ""
                        color: Theme.textMuted
                        font.pixelSize: Theme.bodySize
                    }
                    BookmarkIcon {
                        size: 16
                        folder: row.folder
                        source: row.icon
                    }
                    ColumnLayout {
                        visible: !panel.compact
                        Layout.fillWidth: true
                        spacing: 0
                        Text {
                            Layout.fillWidth: true
                            text: row.title
                            color: Theme.text
                            font.pixelSize: Theme.bodySize
                            font.bold: row.folder
                            elide: Text.ElideRight
                        }
                        Text {
                            Layout.fillWidth: true
                            visible: row.place.length > 0
                            text: row.place
                            color: Theme.textMuted
                            font.pixelSize: Theme.smallSize
                            elide: Text.ElideMiddle
                        }
                    }
                    Item { visible: panel.compact; Layout.fillWidth: true }
                }

                // The left button goes through the dragger (a click comes back here).
                function leftClicked(point) {
                    if (row.folder) tree.toggleExpanded(row.nodeId)
                    else panel.openAddress(row.address, false)
                }
                MouseArea {
                    id: rowMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    acceptedButtons: Qt.MiddleButton | Qt.RightButton
                    onClicked: (event) => {
                        if (event.button === Qt.RightButton) {
                            panel.menuId = row.nodeId
                            rowMenu.popup()
                        } else if (!row.folder) {
                            panel.openAddress(row.address, true)
                        }
                    }
                }

                ToolTip.visible: rowMouse.containsMouse && (panel.compact || !row.folder)
                ToolTip.delay: 600
                ToolTip.text: row.folder ? row.title : row.title + "\n" + row.address
            }
        }
    }

    // Drag a row to move it: between rows, or onto a folder.
    TreeDragger {
        parent: list
        list: list
        model: tree
    }

    ThemedMenu {
        id: rowMenu
        width: 200
        MenuEntry {
            text: qsTr("Open in new tab")
            enabled: !tree.isFolder(panel.menuId)
            onTriggered: panel.openAddress(tree.urlOf(panel.menuId), true)
        }
        MenuEntry { text: qsTr("Edit…"); enabled: !tree.isBar(panel.menuId); onTriggered: editBox.edit(panel.menuId) }
        MenuSeparator {}
        MenuEntry { text: qsTr("Delete"); enabled: !tree.isBar(panel.menuId); onTriggered: tree.remove(panel.menuId) }
    }

    // Renames an item, changes a bookmark's address, and moves it to another folder.
    Popup {
        id: editBox
        property int nodeId: -1
        property bool folder: false
        function edit(id) {
            nodeId = id
            folder = tree.isFolder(id)
            nameField.text = tree.titleOf(id)
            addressField.text = tree.urlOf(id)
            editChooser.load(editChooser.parentOf(id), folder ? id : -1)
            error.text = ""
            open()
            nameField.forceActiveFocus()
        }
        function save() {
            if (tree.edit(nodeId, nameField.text, addressField.text) && editChooser.moveItem(nodeId)) close()
            else error.text = nameField.text.trim().length === 0 ? qsTr("Enter a name.") : qsTr("Enter an address, like example.com.")
        }
        parent: Overlay.overlay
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
