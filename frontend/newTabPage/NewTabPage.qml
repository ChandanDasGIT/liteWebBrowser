import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtWebEngine

// What a new tab shows: the time, a search box, site shortcuts, and what the Shields saved so far.
Rectangle {
    id: page
    required property WebEngineView view

    gradient: Gradient {
        GradientStop { position: 0; color: Theme.ntpTop }
        GradientStop { position: 1; color: Theme.ntpBottom }
    }

    NewTabPageWrap { id: logic }

    // Every tab has a new tab page behind its page: it learns the icons of shortcut sites from it.
    Connections {
        target: page.view
        function onIconChanged() { logic.noteIcon(page.view.url, page.view.icon) }
    }
    UrlBarWrap { id: urlLogic }

    // The page takes clicks itself, so none reach the blank web view under it.
    MouseArea { anchors.fill: parent }

    ColumnLayout {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: -40
        width: Math.min(620, page.width - 48)
        spacing: 8

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: logic.clock
            color: Theme.text
            font.pixelSize: 72
            font.weight: Font.Light
        }
        Text {
            Layout.alignment: Qt.AlignHCenter
            Layout.bottomMargin: 26
            text: logic.date
            color: Theme.textMuted
            font.pixelSize: Theme.titleSize
        }

        TextField {
            id: search
            Layout.fillWidth: true
            implicitHeight: 48
            leftPadding: 22
            rightPadding: 22
            placeholderText: qsTr("Search the web or enter an address")
            placeholderTextColor: Theme.textMuted
            color: Theme.text
            font.pixelSize: Theme.bodySize + 3
            selectByMouse: true
            background: Rectangle {
                radius: height / 2
                color: Theme.fieldBgFocus
                border.width: search.activeFocus ? 2 : 1
                border.color: search.activeFocus ? Theme.fieldBorderFocus : Theme.panelBorder
            }
            onAccepted: {
                const url = urlLogic.resolve(text)
                if (url.toString().length === 0) return
                page.view.url = url
                text = ""
            }
        }

        // Site shortcuts, centred, up to six a row; the last tile adds one.
        Flow {
            id: tiles
            readonly property int count: logic.shortcuts.length + (logic.canAddShortcut ? 1 : 0)
            readonly property int perRow: Math.max(1, Math.floor((parent.width + spacing) / (96 + spacing)))
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 28
            Layout.preferredWidth: Math.min(count, perRow) * (96 + spacing) - spacing
            spacing: 8

            Repeater {
                model: logic.shortcuts
                delegate: ShortcutTile {
                    required property var modelData
                    required property int index
                    title: modelData.title
                    url: modelData.url
                    letter: modelData.letter
                    icon: modelData.icon
                    onActivated: page.view.url = url
                    onEditRequested: shortcutEditor.edit(index, title, url)
                    onRemoveRequested: logic.removeShortcut(index)
                }
            }
            ShortcutTile {
                visible: logic.canAddShortcut
                adder: true
                onActivated: shortcutEditor.add()
            }
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 40
            visible: AppSettingsWrap.newTabStats
            spacing: 48

            Repeater {
                model: [
                    [logic.blockedText, qsTr("Ads and trackers blocked")],
                    [logic.bandwidthText, qsTr("Data saved (estimate)")],
                    [logic.timeText, qsTr("Time saved (estimate)")]
                ]
                delegate: ColumnLayout {
                    id: stat
                    required property var modelData
                    spacing: 2
                    Text {
                        Layout.alignment: Qt.AlignHCenter
                        text: stat.modelData[0]
                        color: Theme.shieldUp
                        font.pixelSize: 30
                        font.bold: true
                    }
                    Text {
                        Layout.alignment: Qt.AlignHCenter
                        text: stat.modelData[1]
                        color: Theme.textMuted
                        font.pixelSize: Theme.smallSize + 1
                    }
                }
            }
        }
    }

    ShortcutEditor {
        id: shortcutEditor
        logic: logic
    }
}
