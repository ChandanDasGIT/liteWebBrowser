import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The folder field of the bookmark boxes (star, bookmark manager, bar, sidebar): a short list
// (Bookmarks bar, Other bookmarks, recent folders, the item's current folder) and "Choose another
// folder…", which opens the whole folder tree with a search.
ColumnLayout {
    id: chooser
    // The folder chosen.
    readonly property int folderId: folders.length > 0 && folderBox.currentIndex >= 0 ? folders[folderBox.currentIndex].id : -1
    readonly property bool choosing: picker.visible
    property var folders: []
    property int lastIndex: 0
    property int excludedId: -1

    // current: the folder to show chosen; excluded: a folder being moved (left out with its subfolders).
    function load(current, excluded) {
        excludedId = excluded
        picker.visible = false
        fill(current)
    }
    function fill(selectId) {
        let list = tree.shortFolderList(selectId, excludedId)
        if (selectId >= 0 && !list.some(f => f.id === selectId))
            list.push({ id: selectId, path: tree.placeOf(selectId) })
        list.push({ id: -2, path: qsTr("Choose another folder…") })
        folders = list
        let index = 0
        for (let i = 0; i < folders.length; ++i)
            if (folders[i].id === selectId) index = i
        folderBox.currentIndex = index
        lastIndex = index
    }
    function parentOf(id) { return tree.parentOf(id) }
    // Moves an item into the chosen folder (no change if it is there already).
    function moveItem(id) { return folderId < 0 || tree.moveInto(id, folderId) }

    spacing: 6

    BookmarkTreeWrap {
        id: tree
        foldersOnly: true
    }

    ComboBox {
        id: folderBox
        Layout.fillWidth: true
        model: chooser.folders
        textRole: "path"
        onActivated: (index) => {
            if (chooser.folders[index].id === -2) {
                currentIndex = chooser.lastIndex
                picker.visible = true
                picker.start()
            } else {
                chooser.lastIndex = index
            }
        }
    }

    FolderPicker {
        id: picker
        Layout.fillWidth: true
        visible: false
        excludeId: chooser.excludedId
        onPicked: (folderId) => {
            visible = false
            chooser.fill(folderId)
        }
        onCancelled: visible = false
    }
}
