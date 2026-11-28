import QtQuick
import QtQuick.Shapes

// A shield, drawn. Filled while Shields are up, an outline while they are down.
Item {
    id: icon
    property color color: Theme.shieldUp
    property bool filled: true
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
            PathSvg { path: "M12 2.5 L19.5 5.5 V11.5 C19.5 16.2 16.3 19.9 12 21.5 C7.7 19.9 4.5 16.2 4.5 11.5 V5.5 Z" }
        }
    }
}
