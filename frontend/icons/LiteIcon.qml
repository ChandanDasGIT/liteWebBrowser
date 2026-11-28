import QtQuick
import QtQuick.Shapes

// A leaf, drawn: the lite mode button. An outline at Off and Medium, filled at Text only.
Item {
    id: icon
    property color color: Theme.text
    property bool filled: false
    property color veinColor: Theme.accentSoft     // the lit button behind it
    property real size: 18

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
            fillColor: icon.filled ? icon.color : "transparent"
            joinStyle: ShapePath.RoundJoin
            PathSvg { path: "M5 19 C5 10.5 10.5 5 19.5 4.5 C19 13.5 13.5 19 5 19 Z" }
        }
        ShapePath {
            strokeColor: icon.filled ? icon.veinColor : icon.color
            strokeWidth: 1.8
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            PathSvg { path: "M4 20 L14 10" }
        }
    }
}
