pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Adds or edits a bookmark or folder: its name, its address (bookmarks only) and its folder.
Popup {
    id: editor
    required property BookmarkManagerWrap logic

    // The node being edited, or -1 while adding.
    property int nodeId: -1
    property bool folder: false

    function show(id, isFolder, title, address, parentId) {
        nodeId = id
        folder = isFolder
        nameField.text = title
        addressField.text = address
        // A folder being edited cannot go inside itself.
        chooser.load(parentId, isFolder && id >= 0 ? id : -1)
        error.text = ""
        open()
        nameField.forceActiveFocus()
        nameField.selectAll()
    }
    function addBookmark(parentId) { show(-1, false, "", "", parentId) }
    function addFolder(parentId) { show(-1, true, "", "", parentId) }
    function edit(id) { show(id, logic.isFolder(id), logic.titleOf(id), logic.urlOf(id), logic.parentOf(id)) }

    function save() {
        const parentId = chooser.folderId >= 0 ? chooser.folderId : logic.rootId
        let ok = false
        if (nodeId >= 0) ok = logic.edit(nodeId, nameField.text, addressField.text, parentId)
        else if (folder) ok = logic.addFolder(parentId, nameField.text) >= 0
        else ok = logic.addBookmark(parentId, nameField.text, addressField.text)
        if (ok) close()
        else if (nameField.text.trim().length === 0 && (folder || nodeId >= 0)) error.text = qsTr("Enter a name.")
        else error.text = qsTr("Enter an address, like example.com.")
    }

    anchors.centerIn: Overlay.overlay
    width: 460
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
            text: editor.folder ? (editor.nodeId >= 0 ? qsTr("Edit folder") : qsTr("New folder"))
                                : (editor.nodeId >= 0 ? qsTr("Edit bookmark") : qsTr("Add bookmark"))
            color: Theme.text
            font.pixelSize: Theme.titleSize
            font.bold: true
        }
        Text { text: qsTr("Name"); color: Theme.text; font.pixelSize: Theme.bodySize }
        TextField {
            id: nameField
            Layout.fillWidth: true
            selectByMouse: true
            onAccepted: editor.save()
        }
        Text { visible: !editor.folder; text: qsTr("Address"); color: Theme.text; font.pixelSize: Theme.bodySize }
        TextField {
            id: addressField
            Layout.fillWidth: true
            visible: !editor.folder
            selectByMouse: true
            placeholderText: "https://"
            onAccepted: editor.save()
        }
        Text { text: qsTr("Folder"); color: Theme.text; font.pixelSize: Theme.bodySize }
        FolderChooser {
            id: chooser
            Layout.fillWidth: true
        }
        Text {
            id: error
            Layout.fillWidth: true
            visible: text.length > 0
            color: Theme.danger
            font.pixelSize: Theme.smallSize + 1
            wrapMode: Text.WordWrap
        }
        RowLayout {
            Layout.alignment: Qt.AlignRight
            Layout.topMargin: 6
            spacing: 8
            Button { text: qsTr("Cancel"); onClicked: editor.close() }
            Button { text: qsTr("Save"); onClicked: editor.save() }
        }
    }
}
