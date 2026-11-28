import QtQuick
import QtQuick.Controls

// A menu item that takes no room while hidden (page and tab menus show only what applies),
// with an optional shortcut hint on the right. A checked entry shows a tick before the hint.
// Bookmark menus give it an icon (a folder, or a link with its site's icon) before the text.
// A text too long for the menu ends in "…"; "tip" then shows in full on hover.
MenuItem {
    id: entry
    property string hint: ""
    property bool showBookmarkIcon: false
    property bool folderIcon: false
    property url iconSource: ""
    property string tip: ""

    height: visible ? implicitHeight : 0
    leftPadding: 14
    rightPadding: 14
    topPadding: 6
    bottomPadding: 6
    indicator: null

    contentItem: Item {
        implicitWidth: (entry.showBookmarkIcon ? icon.width + 10 : 0) + label.implicitWidth + 32 + right.implicitWidth
        implicitHeight: Math.max(label.implicitHeight, entry.showBookmarkIcon ? icon.height : 0)
        BookmarkIcon {
            id: icon
            visible: entry.showBookmarkIcon
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            size: 16
            folder: entry.folderIcon
            source: entry.iconSource
        }
        Text {
            id: label
            anchors.left: entry.showBookmarkIcon ? icon.right : parent.left
            anchors.leftMargin: entry.showBookmarkIcon ? 10 : 0
            anchors.right: right.left
            anchors.rightMargin: right.implicitWidth > 0 ? 16 : 0
            anchors.verticalCenter: parent.verticalCenter
            text: entry.text
            color: entry.enabled ? Theme.text : Theme.textDisabled
            font.pixelSize: Theme.bodySize
            elide: Text.ElideRight
        }
        Row {
            id: right
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            spacing: 10
            Text {
                anchors.verticalCenter: parent.verticalCenter
                visible: entry.checkable && entry.checked
                text: Icons.check
                color: entry.enabled ? Theme.accent : Theme.textDisabled
                font.pixelSize: Theme.bodySize
                font.bold: true
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                visible: entry.hint.length > 0
                text: entry.hint
                color: Theme.textMuted
                font.pixelSize: Theme.smallSize
            }
        }
    }

    background: Item {
        implicitHeight: 30
        Rectangle {
            anchors.fill: parent
            anchors.leftMargin: 5
            anchors.rightMargin: 5
            radius: 6
            visible: entry.enabled && (entry.highlighted || entry.down)
            color: entry.down ? Theme.pressedOverlay : Theme.hoverOverlay
        }
    }

    ToolTip.visible: tip.length > 0 && hovered
    ToolTip.delay: 600
    ToolTip.text: tip
}
