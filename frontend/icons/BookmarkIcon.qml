import QtQuick
import QtQuick.Shapes

// A bookmark's icon, drawn: a folder for folders; for a link the site's icon once LiteWeb has it,
// else a page. Used on the bookmarks bar, in its menus and in the bookmark manager.
Item {
    id: icon
    property bool folder: false
    property url source: ""                 // the site's icon (links)
    property color color: folder ? Theme.accent : Theme.textMuted
    property real size: 16

    readonly property bool hasSiteIcon: !folder && siteIcon.status === Image.Ready && siteIcon.implicitWidth > 0

    implicitWidth: size
    implicitHeight: size

    Image {
        id: siteIcon
        anchors.fill: parent
        visible: icon.hasSiteIcon
        source: icon.folder ? "" : icon.source
        sourceSize: Qt.size(icon.size * 2, icon.size * 2)
        fillMode: Image.PreserveAspectFit
        asynchronous: true
        smooth: true
    }

    Shape {
        visible: !icon.hasSiteIcon
        width: 24
        height: 24
        scale: icon.size / 24
        transformOrigin: Item.TopLeft
        preferredRendererType: Shape.CurveRenderer

        // A folder: tab on the top left, filled softly.
        ShapePath {
            strokeColor: icon.folder ? icon.color : "transparent"
            strokeWidth: icon.folder ? 2 : 0
            fillColor: icon.folder ? Qt.rgba(icon.color.r, icon.color.g, icon.color.b, 0.28) : "transparent"
            joinStyle: ShapePath.RoundJoin
            PathSvg { path: "M3 6.5 C3 5.4 3.9 4.5 5 4.5 H9.6 L11.6 6.8 H19 C20.1 6.8 21 7.7 21 8.8 V17.5 C21 18.6 20.1 19.5 19 19.5 H5 C3.9 19.5 3 18.6 3 17.5 Z" }
        }
        // A page with a folded corner.
        ShapePath {
            strokeColor: icon.folder ? "transparent" : icon.color
            strokeWidth: icon.folder ? 0 : 2
            fillColor: "transparent"
            joinStyle: ShapePath.RoundJoin
            PathSvg { path: "M6 3.5 H14 L19 8.5 V19 C19 19.8 18.3 20.5 17.5 20.5 H6.5 C5.7 20.5 5 19.8 5 19 V5 C5 4.2 5.7 3.5 6.5 3.5 Z M14 3.5 V8.5 H19" }
        }
    }
}
