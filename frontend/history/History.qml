pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The history, shown in its own tab (browser://history): visits by day, newest first, with search,
// removing visits or whole sites, and clearing browsing data.
Rectangle {
    id: history
    required property TabBarWrap tabs

    color: Theme.panelBg

    HistoryWrap { id: logic }

    property int menuVisit: -1
    property string menuAddress: ""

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
                text: qsTr("History")
                color: Theme.text
                font.pixelSize: Theme.titleSize + 2
                font.bold: true
            }
            Item { Layout.fillWidth: true }
            TextField {
                Layout.preferredWidth: 260
                placeholderText: qsTr("Search history")
                selectByMouse: true
                onTextChanged: logic.search = text
                Keys.onEscapePressed: text = ""
            }
            Button { text: qsTr("Clear browsing data…"); onClicked: clearDialog.open() }
        }

        Text {
            Layout.fillWidth: true
            text: logic.visitCount === 1 ? qsTr("1 visit") : qsTr("%1 visits").arg(logic.visitCount)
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
                text: logic.search.length > 0 ? qsTr("No visits match \"%1\".").arg(logic.search)
                                             : qsTr("No history yet. Pages you open show up here.")
                color: Theme.textMuted
                font.pixelSize: Theme.bodySize + 1
            }

            ListView {
                anchors.fill: parent
                anchors.margins: 6
                model: logic
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}

                delegate: Item {
                    id: row
                    required property bool heading
                    required property string label
                    required property int visit
                    required property string title
                    required property string address
                    required property string time

                    width: ListView.view.width
                    height: heading ? 40 : 36

                    Text {
                        visible: row.heading
                        anchors.left: parent.left
                        anchors.leftMargin: 10
                        anchors.bottom: parent.bottom
                        anchors.bottomMargin: 6
                        text: row.label
                        color: Theme.text
                        font.pixelSize: Theme.bodySize + 1
                        font.bold: true
                    }

                    Rectangle {
                        visible: !row.heading
                        anchors.fill: parent
                        radius: 6
                        color: visitMouse.containsMouse || (visitMenu.opened && history.menuVisit === row.visit)
                               ? Theme.hoverOverlay : "transparent"

                        MouseArea {
                            id: visitMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            acceptedButtons: Qt.LeftButton | Qt.RightButton
                            onClicked: (mouse) => {
                                if (mouse.button === Qt.RightButton) {
                                    history.menuVisit = row.visit
                                    history.menuAddress = row.address
                                    visitMenu.popup()
                                } else {
                                    history.tabs.newTab(row.address)
                                }
                            }
                        }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 6
                            spacing: 12
                            Text {
                                Layout.preferredWidth: 56
                                text: row.time
                                color: Theme.textMuted
                                font.pixelSize: Theme.smallSize + 1
                            }
                            Text {
                                Layout.preferredWidth: Math.min(implicitWidth, 420)
                                text: row.title
                                color: Theme.text
                                font.pixelSize: Theme.bodySize + 1
                                elide: Text.ElideRight
                            }
                            Text {
                                Layout.fillWidth: true
                                text: row.address
                                color: Theme.textMuted
                                font.pixelSize: Theme.smallSize + 1
                                elide: Text.ElideMiddle
                            }
                            IconButton {
                                id: moreButton
                                size: 28
                                glyph: Icons.more
                                tooltip: qsTr("More")
                                opacity: visitMouse.containsMouse || hovered || (visitMenu.opened && history.menuVisit === row.visit) ? 1 : 0
                                onClicked: {
                                    history.menuVisit = row.visit
                                    history.menuAddress = row.address
                                    visitMenu.popup(moreButton, moreButton.width - visitMenu.width, moreButton.height)
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    ThemedMenu {
        id: visitMenu
        width: 240
        MenuEntry { text: qsTr("Open in new tab"); onTriggered: history.tabs.newTab(history.menuAddress) }
        MenuSeparator {}
        MenuEntry { text: qsTr("Remove from history"); onTriggered: logic.removeVisit(history.menuVisit) }
        MenuEntry { text: qsTr("Remove all visits to this site"); onTriggered: logic.removeSite(history.menuAddress) }
    }

    ClearDataDialog {
        id: clearDialog
        logic: logic
    }
}
