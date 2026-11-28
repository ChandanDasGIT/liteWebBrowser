import QtQuick
import QtQuick.Shapes

// A speaker with sound waves, or crossed out when muted.
Item {
    id: icon
    property color color: Theme.textMuted
    property bool muted: false
    property real size: 14

    implicitWidth: size
    implicitHeight: size

    Shape {
        width: 24
        height: 24
        scale: icon.size / 24
        transformOrigin: Item.TopLeft
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: icon.color
            strokeWidth: 2
            fillColor: icon.color
            joinStyle: ShapePath.RoundJoin
            PathSvg { path: "M4 9 H8 L13 4.5 V19.5 L8 15 H4 Z" }
        }
        ShapePath {
            strokeColor: icon.color
            strokeWidth: 2.2
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            PathSvg { path: icon.muted ? "M16 9 L22 15 M22 9 L16 15" : "M16.5 8.5 C18 10 18 14 16.5 15.5 M19 6 C22 9 22 15 19 18" }
        }
    }
}
