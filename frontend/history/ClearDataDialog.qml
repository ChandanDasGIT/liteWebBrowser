import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// "Clear browsing data": history over a time range, and cookies and cached files (all at once).
Popup {
    id: dialog
    required property HistoryWrap logic

    anchors.centerIn: Overlay.overlay
    width: 440
    modal: true
    focus: true
    padding: 20
    background: Rectangle {
        radius: Theme.panelRadius
        color: Theme.panelBg
        border.color: Theme.panelBorder
    }
    onOpened: {
        historyBox.checked = true
        cookiesBox.checked = false
        cacheBox.checked = false
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        Text {
            text: qsTr("Clear browsing data")
            color: Theme.text
            font.pixelSize: Theme.titleSize
            font.bold: true
        }
        RowLayout {
            spacing: 12
            Text { text: qsTr("History from"); color: Theme.text; font.pixelSize: Theme.bodySize }
            ComboBox {
                id: range
                Layout.preferredWidth: 200
                model: [qsTr("The last hour"), qsTr("The last 24 hours"), qsTr("The last 7 days"), qsTr("All time")]
                currentIndex: 0
            }
        }
        CheckBox { id: historyBox; text: qsTr("Browsing history") }
        CheckBox { id: cookiesBox; text: qsTr("Cookies (all time; signs you out of sites)") }
        CheckBox { id: cacheBox; text: qsTr("Cached images and files (all time)") }
        RowLayout {
            Layout.alignment: Qt.AlignRight
            Layout.topMargin: 6
            spacing: 8
            Button { text: qsTr("Cancel"); onClicked: dialog.close() }
            Button {
                text: qsTr("Clear")
                onClicked: {
                    NotifierWrap.show(dialog.logic.clearData(range.currentIndex, historyBox.checked, cookiesBox.checked,
                                                            cacheBox.checked))
                    dialog.close()
                }
            }
        }
    }
}
