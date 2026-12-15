import QtQuick
import TetrisConfig

// Small custom slider: no Qt Quick Controls dependency, just a wide hit area,
// click-to-set, drag-to-scrub and mouse-wheel support.
Item {
    id: root

    property real value: 0.5
    property color fillColor: TetrisConfig.cyan
    signal moved(real newValue)

    implicitHeight: 26

    readonly property real clampedValue: Math.max(0.0, Math.min(1.0, root.value))

    Rectangle {
        id: track
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        height: 4
        radius: 2
        color: Qt.rgba(1, 1, 1, 0.09)

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: track.width * root.clampedValue
            height: 4
            radius: 2
            color: root.fillColor
            opacity: area.pressed || area.containsMouse ? 1.0 : 0.86

            Behavior on opacity {
                NumberAnimation { duration: 120 }
            }
        }

        Rectangle {
            x: Math.max(0.0, Math.min(track.width - width, track.width * root.clampedValue - width / 2))
            anchors.verticalCenter: parent.verticalCenter
            width: 10
            height: 10
            radius: 5
            color: "#F4F7FF"
            border.width: 1
            border.color: root.fillColor
            scale: area.pressed ? 1.24 : (area.containsMouse ? 1.12 : 1.0)

            Behavior on scale {
                NumberAnimation { duration: 90; easing.type: Easing.OutCubic }
            }
        }
    }

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        preventStealing: true
        cursorShape: Qt.PointingHandCursor

        function setFromX(mouseX) {
            root.moved(Math.max(0.0, Math.min(1.0, mouseX / width)));
        }

        onPressed: (mouse) => setFromX(mouse.x)
        onPositionChanged: (mouse) => {
            if (pressed)
                setFromX(mouse.x);
        }
        onWheel: (wheel) => {
            const step = wheel.angleDelta.y >= 0 ? 0.05 : -0.05;
            root.moved(Math.max(0.0, Math.min(1.0, root.clampedValue + step)));
            wheel.accepted = true;
        }
    }
}
