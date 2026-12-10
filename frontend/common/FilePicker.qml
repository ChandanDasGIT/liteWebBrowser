pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qt.labs.folderlistmodel

// Picks the file to import, or where to export: folders and the files nameFilters lets through, a
// path field, a file name field. Double-click opens a folder or picks a file.
Popup {
    id: picker
    required property string importTitle
    required property string exportTitle
    required property string importHint
    required property string defaultName
    required property list<string> nameFilters
    readonly property FilePickerWrap logic: FilePickerWrap {}
    property bool saveMode: false
    property url folder: logic.fileUrl(logic.homeFolder())
    // Export asks before replacing a file: the first Save on an existing name only warns.
    property string replacePath: ""

    signal fileConfirmed(string path, bool save)

    function openPicker(save) {
        saveMode = save
        nameField.text = save ? defaultName : ""
        replacePath = ""
        open()
        list.positionViewAtBeginning()
        nameField.forceActiveFocus()
    }
    function confirm() {
        const typed = nameField.text.trim()
        if (typed.length === 0) return
        const home = logic.homeFolder()
        const base = logic.localPath(folderModel.folder)
        let full = typed === "~" ? home
                 : typed.startsWith("~/") ? home + typed.substring(1)
                 : typed.startsWith("/") ? typed
                 : base + "/" + typed
        // A trailing slash means a folder: go there instead.
        if (full.endsWith("/")) {
            folder = logic.fileUrl(full)
            nameField.text = ""
            return
        }
        if (!saveMode && !logic.fileExists(full)) {
            warning.text = qsTr("There is no file %1.").arg(full)
            return
        }
        if (saveMode && logic.fileExists(full) && replacePath !== full) {
            replacePath = full
            warning.text = qsTr("%1 already exists. Press Save again to replace it.").arg(typed)
            return
        }
        close()
        fileConfirmed(full, saveMode)
    }

    anchors.centerIn: Overlay.overlay
    width: Math.min(640, parent ? parent.width - 40 : 640)
    height: Math.min(460, parent ? parent.height - 40 : 460)
    modal: true
    focus: true
    padding: 18
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    onClosed: warning.text = ""

    background: Rectangle {
        radius: Theme.panelRadius
        color: Theme.panelBg
        border.color: Theme.panelBorder
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        Text {
            text: picker.saveMode ? picker.exportTitle : picker.importTitle
            color: Theme.text
            font.pixelSize: Theme.titleSize
            font.bold: true
        }
        Text {
            Layout.fillWidth: true
            visible: !picker.saveMode
            text: picker.importHint
            color: Theme.textMuted
            font.pixelSize: Theme.smallSize + 1
            wrapMode: Text.WordWrap
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Button {
                text: qsTr("Up")
                enabled: folderModel.parentFolder.toString().length > 0
                onClicked: picker.folder = folderModel.parentFolder
            }
            TextField {
                id: pathField
                Layout.fillWidth: true
                text: picker.logic.localPath(folderModel.folder)
                selectByMouse: true
                onAccepted: picker.folder = picker.logic.fileUrl(text)
            }
            CheckBox {
                id: hidden
                text: qsTr("Hidden")
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Theme.toolbarBg
            radius: 8
            clip: true

            ListView {
                id: list
                anchors.fill: parent
                anchors.margins: 4
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}

                model: FolderListModel {
                    id: folderModel
                    folder: picker.folder
                    showDirsFirst: true
                    showDotAndDotDot: false
                    showHidden: hidden.checked
                    nameFilters: picker.nameFilters
                }

                delegate: Rectangle {
                    id: entry
                    required property string fileName
                    required property url fileUrl
                    required property bool fileIsDir

                    width: ListView.view.width
                    height: 30
                    radius: 6
                    color: entryMouse.containsMouse ? Theme.hoverOverlay : "transparent"

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 10
                        spacing: 10
                        Text {
                            Layout.preferredWidth: 14
                            horizontalAlignment: Text.AlignHCenter
                            text: entry.fileIsDir ? Icons.folderClosed : Icons.page
                            color: entry.fileIsDir ? Theme.accent : Theme.textMuted
                            font.pixelSize: entry.fileIsDir ? Theme.bodySize + 3 : Theme.iconSize - 4
                        }
                        Text {
                            Layout.fillWidth: true
                            text: entry.fileName
                            color: entry.fileName.startsWith(".") ? Theme.textMuted : Theme.text
                            font.pixelSize: Theme.bodySize
                            elide: Text.ElideRight
                        }
                    }
                    MouseArea {
                        id: entryMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: if (!entry.fileIsDir) nameField.text = entry.fileName
                        onDoubleClicked: {
                            if (entry.fileIsDir) {
                                picker.folder = entry.fileUrl
                            } else {
                                nameField.text = entry.fileName
                                picker.confirm()
                            }
                        }
                    }
                }
            }
        }

        Text {
            id: warning
            Layout.fillWidth: true
            visible: text.length > 0
            color: Theme.danger
            font.pixelSize: Theme.smallSize + 1
            wrapMode: Text.WordWrap
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Text { text: qsTr("File"); color: Theme.text; font.pixelSize: Theme.bodySize }
            TextField {
                id: nameField
                Layout.fillWidth: true
                selectByMouse: true
                onTextChanged: { picker.replacePath = ""; warning.text = "" }
                onAccepted: picker.confirm()
            }
            Button { text: picker.saveMode ? qsTr("Save") : qsTr("Open"); onClicked: picker.confirm() }
            Button { text: qsTr("Cancel"); onClicked: picker.close() }
        }
    }
}
