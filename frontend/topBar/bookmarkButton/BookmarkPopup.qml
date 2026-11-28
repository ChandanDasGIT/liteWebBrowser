import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The box under the star: the bookmark's name and folder, asked before it is added. For a page
// that is bookmarked already it changes them, or removes the bookmark. The folder list is short
// (Bookmarks bar, Other bookmarks, the folders used lately); "Choose another folder…" opens the
// folder tree.
Popup {
    id: box
    required property BookmarkButtonWrap logic
    // Whether the page had a bookmark when the box opened.
    property bool editing: false
    // For the tests and the New folder button: the folder chosen.
    readonly property int folderId: chooser.folderId

    function show(pageTitle) {
        editing = logic.bookmarked
        nameField.text = logic.startName(pageTitle)
        chooser.load(logic.startFolder(), -1)
        newFolderRow.visible = false
        open()
        nameField.forceActiveFocus()
        nameField.selectAll()
    }
    function done() {
        if (chooser.folderId < 0) return
        if (logic.save(nameField.text, chooser.folderId)) close()
    }
    function makeFolder() {
        const id = logic.newFolder(chooser.folderId < 0 ? logic.startFolder() : chooser.folderId, newFolderField.text)
        if (id < 0) return
        newFolderRow.visible = false
        chooser.fill(id)
    }

    width: 360
    padding: 16
    modal: false
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    background: Rectangle {
        radius: Theme.panelRadius
        color: Theme.panelBg
        border.color: Theme.panelBorder
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        Text {
            text: box.editing ? qsTr("Edit bookmark") : qsTr("Add bookmark")
            color: Theme.text
            font.pixelSize: Theme.titleSize - 2
            font.bold: true
        }
        Text { text: qsTr("Name"); color: Theme.text; font.pixelSize: Theme.bodySize }
        TextField {
            id: nameField
            Layout.fillWidth: true
            selectByMouse: true
            onAccepted: box.done()
        }
        RowLayout {
            Layout.fillWidth: true
            Text { Layout.fillWidth: true; text: qsTr("Folder"); color: Theme.text; font.pixelSize: Theme.bodySize }
            Button {
                text: qsTr("New folder…")
                flat: true
                onClicked: {
                    newFolderField.text = ""
                    newFolderRow.visible = true
                    newFolderField.forceActiveFocus()
                }
            }
        }
        FolderChooser {
            id: chooser
            Layout.fillWidth: true
        }
        RowLayout {
            id: newFolderRow
            Layout.fillWidth: true
            visible: false
            spacing: 6
            TextField {
                id: newFolderField
                Layout.fillWidth: true
                placeholderText: qsTr("Name of the new folder")
                selectByMouse: true
                onAccepted: box.makeFolder()
            }
            Button { text: qsTr("Create"); onClicked: box.makeFolder() }
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 6
            spacing: 8
            Button {
                visible: box.editing
                text: qsTr("Remove")
                onClicked: {
                    box.logic.remove()
                    box.close()
                }
            }
            Item { Layout.fillWidth: true }
            Button { text: qsTr("Cancel"); onClicked: box.close() }
            Button { text: qsTr("Done"); onClicked: box.done() }
        }
    }
}
