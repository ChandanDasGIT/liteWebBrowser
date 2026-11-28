pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// "Choose another folder…" (FolderChooser): every folder as a tree (folders open and close), with
// a search. Picking one hands it back. excludeId leaves out a folder being moved, with its subfolders.
ColumnLayout {
    id: picker
    property int excludeId: -1
    signal picked(int folderId)
    signal cancelled()

    function start() {
        searchField.text = ""
        searchField.forceActiveFocus()
    }

    spacing: 6

    BookmarkTreeWrap {
        id: tree
        foldersOnly: true
        excludeId: picker.excludeId
        search: searchField.text
    }

    TextField {
        id: searchField
        Layout.fillWidth: true
        placeholderText: qsTr("Search folders")
        selectByMouse: true
        Keys.onEscapePressed: picker.cancelled()
    }

    Rectangle {
        Layout.fillWidth: true
        Layout.preferredHeight: 240
        radius: 8
        color: Theme.fieldBg
        clip: true

        Text {
            anchors.centerIn: parent
            visible: tree.rowCount === 0
            text: qsTr("No folder is called that.")
            color: Theme.textMuted
            font.pixelSize: Theme.bodySize
        }

        ListView {
            id: list
            anchors.fill: parent
            anchors.margins: 4
            model: tree
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { policy: list.contentHeight > list.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff }

            delegate: Rectangle {
                id: row
                required property int nodeId
                required property string title
                required property int depth
                required property bool expanded
                required property bool empty
                required property string place

                width: ListView.view.width - 10
                height: place.length > 0 ? 40 : 28
                radius: 6
                color: rowMouse.containsMouse ? Theme.hoverOverlay : "transparent"

                Row {
                    anchors.left: parent.left
                    anchors.leftMargin: 6 + row.depth * 16
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 6
                    // Opens or closes the folder; the rest of the row picks it.
                    Text {
                        width: 14
                        anchors.verticalCenter: parent.verticalCenter
                        horizontalAlignment: Text.AlignHCenter
                        text: row.empty || row.place.length > 0 ? "" : row.expanded ? Icons.folderOpen : Icons.folderClosed
                        color: Theme.textMuted
                        font.pixelSize: Theme.bodySize + 1
                        MouseArea {
                            anchors.fill: parent
                            anchors.margins: -4
                            enabled: parent.text.length > 0
                            onClicked: tree.toggleExpanded(row.nodeId)
                        }
                    }
                    BookmarkIcon { anchors.verticalCenter: parent.verticalCenter; size: 16; folder: true }
                    Column {
                        anchors.verticalCenter: parent.verticalCenter
                        width: parent.width - 60
                        Text {
                            width: parent.width
                            text: row.title
                            color: Theme.text
                            font.pixelSize: Theme.bodySize
                            elide: Text.ElideRight
                        }
                        Text {
                            width: parent.width
                            visible: row.place.length > 0
                            text: row.place
                            color: Theme.textMuted
                            font.pixelSize: Theme.smallSize
                            elide: Text.ElideMiddle
                        }
                    }
                }
                MouseArea {
                    id: rowMouse
                    anchors.fill: parent
                    anchors.leftMargin: 26 + row.depth * 16
                    hoverEnabled: true
                    onClicked: picker.picked(row.nodeId)
                }
            }
        }
    }

    RowLayout {
        Layout.alignment: Qt.AlignRight
        Button { text: qsTr("Back"); onClicked: picker.cancelled() }
    }
}
