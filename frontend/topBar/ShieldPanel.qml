import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The Shields panel under the shield button: Shields up/down for this site, what was blocked,
// and the way to the filter lists.
Popup {
    id: panel
    required property ShieldButtonWrap logic
    signal shieldsToggled()
    signal settingsRequested()

    width: 300
    padding: 18
    modal: false
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    background: Rectangle {
        radius: Theme.panelRadius
        color: Theme.panelBg
        border.color: Theme.panelBorder
    }

    contentItem: ColumnLayout {
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            ShieldIcon {
                size: 26
                filled: panel.logic.shieldsUp
                color: panel.logic.shieldsUp ? Theme.shieldUp : Theme.shieldDown
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0
                Text {
                    Layout.fillWidth: true
                    text: panel.logic.webPage ? panel.logic.site : qsTr("This page")
                    color: Theme.text
                    font.pixelSize: Theme.bodySize + 2
                    font.bold: true
                    elide: Text.ElideMiddle
                }
                Text {
                    text: !panel.logic.shieldsEnabled ? qsTr("Shields are off everywhere (Settings)")
                        : panel.logic.shieldsUp ? qsTr("Shields are UP") : qsTr("Shields are DOWN")
                    color: panel.logic.shieldsUp ? Theme.shieldUp : Theme.textMuted
                    font.pixelSize: Theme.smallSize + 1
                }
            }
            Switch {
                enabled: panel.logic.webPage && panel.logic.shieldsEnabled
                checked: panel.logic.shieldsUp
                onToggled: {
                    panel.logic.shieldsUp = checked
                    panel.shieldsToggled()
                }
            }
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.divider }

        RowLayout {
            Layout.fillWidth: true
            Text {
                Layout.fillWidth: true
                text: qsTr("Ads and trackers blocked on this page")
                color: Theme.textMuted
                font.pixelSize: Theme.bodySize
                wrapMode: Text.WordWrap
            }
            Text {
                text: panel.logic.blockedCount
                color: Theme.text
                font.pixelSize: Theme.titleSize + 4
                font.bold: true
            }
        }

        Text {
            Layout.fillWidth: true
            visible: !panel.logic.shieldsUp && panel.logic.webPage
            text: qsTr("Turn Shields down when a site does not work right. The page reloads.")
            color: Theme.textMuted
            font.pixelSize: Theme.smallSize + 1
            wrapMode: Text.WordWrap
        }

        Text {
            Layout.fillWidth: true
            text: panel.logic.status
            color: Theme.textMuted
            font.pixelSize: Theme.smallSize
            wrapMode: Text.WordWrap
        }

        Button {
            Layout.alignment: Qt.AlignRight
            text: qsTr("Filter lists…")
            flat: true
            onClicked: {
                panel.close()
                panel.settingsRequested()
            }
        }
    }
}
