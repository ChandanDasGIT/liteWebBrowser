pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The user scripts, shown in their own tab (browser://scripts): each script's name, sites and an
// on/off switch; new, edit, delete. The scripts are .js files in a folder, so any editor works too.
Rectangle {
    id: page
    color: Theme.panelBg

    UserScriptsWrap { id: logic }

    property string menuFile: ""
    property bool menuHasError: false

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
                text: qsTr("User scripts")
                color: Theme.text
                font.pixelSize: Theme.titleSize + 2
                font.bold: true
            }
            Item { Layout.fillWidth: true }
            Button { text: qsTr("New script…"); onClicked: editor.create() }
            Button { text: qsTr("Open folder"); onClicked: logic.openFolder() }
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("Scripts are .js files in %1; edit them here or in any editor. The header's @match, @include, "
                       + "@exclude and @run-at decide where and when a script runs. Changes apply to pages loaded "
                       + "afterwards. A script can read and change everything on the sites it runs on: only add "
                       + "scripts you trust.").arg(logic.folder)
            color: Theme.textMuted
            font.pixelSize: Theme.smallSize + 1
            wrapMode: Text.WordWrap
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
                visible: logic.scriptCount === 0
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: qsTr("No scripts yet. \"New script…\" starts one from a template.")
                color: Theme.textMuted
                font.pixelSize: Theme.bodySize + 1
            }

            ListView {
                anchors.fill: parent
                anchors.margins: 6
                model: logic
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}

                delegate: Rectangle {
                    id: row
                    required property string file
                    required property string name
                    required property string description
                    required property string sites
                    required property bool scriptOn
                    required property bool separate
                    required property string scriptError
                    required property string requireProblem

                    width: ListView.view.width
                    height: Math.max(58, texts.implicitHeight + 18)
                    radius: 6
                    color: rowMouse.containsMouse ? Theme.hoverOverlay : "transparent"

                    MouseArea {
                        id: rowMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        onDoubleClicked: editor.edit(row.file)
                    }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 6
                        spacing: 12
                        ColumnLayout {
                            id: texts
                            Layout.fillWidth: true
                            spacing: 2
                            Text {
                                Layout.fillWidth: true
                                text: row.description.length > 0 ? row.name + "  —  " + row.description : row.name
                                color: row.scriptOn ? Theme.text : Theme.textMuted
                                font.pixelSize: Theme.bodySize + 1
                                elide: Text.ElideRight
                            }
                            Text {
                                Layout.fillWidth: true
                                text: row.sites + (row.separate ? qsTr("  ·  separate from the page") : "") + "  ·  " + row.file
                                color: Theme.textMuted
                                font.pixelSize: Theme.smallSize + 1
                                elide: Text.ElideMiddle
                            }
                            // Its @require files are not all here: it does not run until they are.
                            Text {
                                Layout.fillWidth: true
                                visible: row.requireProblem.length > 0
                                text: qsTr("Not running yet. ") + row.requireProblem
                                color: Theme.danger
                                font.pixelSize: Theme.smallSize + 1
                                wrapMode: Text.Wrap
                            }
                            Text {
                                Layout.fillWidth: true
                                visible: row.scriptError.length > 0
                                text: qsTr("Last error: ") + row.scriptError
                                color: Theme.danger
                                font.pixelSize: Theme.smallSize + 1
                                wrapMode: Text.Wrap
                                maximumLineCount: 4
                                elide: Text.ElideRight
                            }
                        }
                        Button {
                            visible: row.requireProblem.length > 0 && row.requireProblem.indexOf(qsTr("Downloading")) !== 0
                            text: qsTr("Retry")
                            flat: true
                            onClicked: logic.retryRequires(row.file)
                        }
                        Switch {
                            checked: row.scriptOn
                            onToggled: logic.setEnabled(row.file, checked)
                        }
                        Button { text: qsTr("Edit…"); flat: true; onClicked: editor.edit(row.file) }
                        IconButton {
                            id: moreButton
                            size: 28
                            glyph: Icons.more
                            tooltip: qsTr("More")
                            onClicked: {
                                page.menuFile = row.file
                                page.menuHasError = row.scriptError.length > 0
                                scriptMenu.popup(moreButton, moreButton.width - scriptMenu.width, moreButton.height)
                            }
                        }
                    }
                }
            }
        }
    }

    ThemedMenu {
        id: scriptMenu
        width: 180
        MenuEntry { text: qsTr("Clear error"); visible: page.menuHasError; onTriggered: logic.clearError(page.menuFile) }
        MenuEntry { text: qsTr("Delete"); onTriggered: confirm.ask(page.menuFile) }
    }

    ScriptEditor {
        id: editor
        logic: logic
    }

    Popup {
        id: confirm
        property string file: ""
        function ask(name) {
            file = name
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
                text: qsTr("Delete the script %1? Its file is deleted too.").arg(confirm.file)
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
                        logic.remove(confirm.file)
                        confirm.close()
                    }
                }
            }
        }
    }
}
