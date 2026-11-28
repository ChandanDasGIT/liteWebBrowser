import QtQuick

// Dragging bookmarks in a tree list (the bookmark manager, the sidebar's Bookmarks view). Lies over
// the list and takes its left button: a press that moves 8 px becomes a drag; a press without moving
// is the row's click (row.leftClicked(point)). Right and middle buttons, hover and the wheel reach
// the rows and the list as before. It survives the list being rebuilt while a folder opens under the
// drag. Shows where a drop lands: a line between rows, or a lit folder for "inside". Holding over a
// closed folder opens it; near the top or bottom edge the list scrolls.
Item {
    id: dragger
    required property ListView list
    required property BookmarkTreeWrap model

    readonly property bool active: draggedId >= 0
    property int draggedId: -1
    property string draggedTitle: ""
    property int targetId: -1
    property int where: -1              // 0 before, 1 inside, 2 after
    property point pointer: Qt.point(0, 0)
    // A drop just ended: the row's click that follows the release is not a click.
    property bool justDropped: false

    // Where a row's icon starts: indentBase + depth * indentStep (the drop line starts there).
    property real indentBase: 30
    property real indentStep: 14

    // Rows move 8 px before a press becomes a drag, so clicks stay clicks.
    readonly property int threshold: 8

    function begin(id, title) {
        if (model.search.length > 0 || model.isBar(id)) return false
        draggedId = id
        draggedTitle = title
        list.interactive = false
        return true
    }
    // pos: in the list's own coordinates.
    function update(pos) {
        if (!active) return
        pointer = pos
        scroller.direction = pos.y < 28 ? -1 : pos.y > list.height - 28 ? 1 : 0
        const y = pos.y + list.contentY
        const row = list.itemAt(pos.x, y)
        if (!row || row.nodeId === undefined) {
            targetId = -1
            openTimer.stop()
            return
        }
        const part = (y - row.y) / row.height
        let w = row.folder ? (part < 0.25 ? 0 : part > 0.75 ? 2 : 1) : (part < 0.5 ? 0 : 2)
        if (!model.canDrop(draggedId, row.nodeId, w) && w === 1) w = part < 0.5 ? 0 : 2
        if (model.canDrop(draggedId, row.nodeId, w)) {
            targetId = row.nodeId
            where = w
            marker.place(row, w)
        } else {
            targetId = -1
        }
        if (w === 1 && row.folder && !row.expanded) {
            if (openTimer.folderId !== row.nodeId) {
                openTimer.folderId = row.nodeId
                openTimer.restart()
            }
        } else {
            openTimer.stop()
            openTimer.folderId = -1
        }
    }
    function end() {
        if (!active) return
        if (targetId >= 0) model.drop(draggedId, targetId, where)
        draggedId = -1
        targetId = -1
        openTimer.stop()
        openTimer.folderId = -1
        scroller.direction = 0
        list.interactive = true
        justDropped = true
        Qt.callLater(() => { dragger.justDropped = false })
    }

    anchors.fill: list
    z: 10

    MouseArea {
        id: area
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton
        preventStealing: true
        property point pressPoint
        property int pressedId: -1
        property string pressedTitle: ""
        // Moved past the threshold: never a click, even when the drag itself is not allowed.
        property bool moved: false
        function rowAt(x, y) { return dragger.list.itemAt(x, y + dragger.list.contentY) }
        onPressed: (event) => {
            pressPoint = Qt.point(event.x, event.y)
            const row = rowAt(event.x, event.y)
            pressedId = row && row.nodeId !== undefined ? row.nodeId : -1
            pressedTitle = row && row.title !== undefined ? row.title : ""
            moved = false
        }
        onPositionChanged: (event) => {
            if (!pressed) return
            if (!moved && Math.abs(event.x - pressPoint.x) + Math.abs(event.y - pressPoint.y) > dragger.threshold) {
                moved = true
                if (pressedId >= 0) dragger.begin(pressedId, pressedTitle)
            }
            if (dragger.active) dragger.update(Qt.point(event.x, event.y))
        }
        onReleased: (event) => {
            if (dragger.active) {
                dragger.end()
                return
            }
            if (moved) return
            const row = rowAt(event.x, event.y)
            if (row && row.leftClicked) row.leftClicked(row.mapFromItem(area, event.x, event.y))
        }
    }

    Timer {
        id: openTimer
        property int folderId: -1
        interval: 700
        onTriggered: if (folderId >= 0) dragger.model.toggleExpanded(folderId)
    }
    Timer {
        id: scroller
        property int direction: 0
        interval: 30
        repeat: true
        running: dragger.active && direction !== 0
        onTriggered: {
            const most = Math.max(0, dragger.list.contentHeight - dragger.list.height)
            dragger.list.contentY = Math.max(0, Math.min(most, dragger.list.contentY + direction * 12))
        }
    }

    // Where the drop lands: a line between rows, or the folder lit up.
    Item {
        id: marker
        visible: dragger.active && dragger.targetId >= 0
        property real rowY: 0
        property real rowHeight: 0
        property real indent: 0
        function place(row, w) {
            rowY = row.y - dragger.list.contentY
            rowHeight = row.height
            indent = dragger.indentBase + (row.depth !== undefined ? row.depth : 0) * dragger.indentStep
        }
        Rectangle {
            visible: dragger.where !== 1
            x: marker.indent
            width: dragger.width - marker.indent - 8
            height: 2
            radius: 1
            y: (dragger.where === 0 ? marker.rowY : marker.rowY + marker.rowHeight) - 1
            color: Theme.accent
        }
        Rectangle {
            visible: dragger.where === 1
            x: 4
            y: marker.rowY + 1
            width: dragger.width - 8
            height: marker.rowHeight - 2
            radius: 6
            color: "transparent"
            border.color: Theme.accent
            border.width: 2
        }
    }

    // The item being dragged, under the pointer.
    Rectangle {
        visible: dragger.active
        x: Math.min(dragger.pointer.x + 12, dragger.width - width)
        y: dragger.pointer.y + 8
        width: Math.min(ghostText.implicitWidth + 20, 260)
        height: 26
        radius: 6
        color: Theme.panelBg
        border.color: Theme.panelBorder
        opacity: 0.92
        Text {
            id: ghostText
            anchors.verticalCenter: parent.verticalCenter
            x: 10
            width: parent.width - 20
            text: dragger.draggedTitle
            color: Theme.text
            font.pixelSize: Theme.bodySize
            elide: Text.ElideRight
        }
    }
}
