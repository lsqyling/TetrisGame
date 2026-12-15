import QtQuick
import TetrisConfig

// Reusable glass-like card background. Content is placed as a sibling Item so
// every component stays explicit and qmlcachegen-friendly.
Rectangle {
    id: root

    color: TetrisConfig.panelBg
    radius: 20
    border.width: 1
    border.color: TetrisConfig.panelBorder

    Rectangle {
        anchors.fill: parent
        radius: parent.radius
        gradient: Gradient {
            GradientStop { position: 0.0;  color: Qt.rgba(1, 1, 1, 0.050) }
            GradientStop { position: 0.42; color: Qt.rgba(1, 1, 1, 0.000) }
            GradientStop { position: 1.0;  color: Qt.rgba(0, 0, 0, 0.10) }
        }
    }

    Rectangle {
        anchors.top: parent.top
        anchors.topMargin: 1
        anchors.horizontalCenter: parent.horizontalCenter
        width: parent.width * 0.48
        height: 1
        radius: 0.5
        gradient: Gradient {
            GradientStop { position: 0.0;  color: Qt.rgba(1, 1, 1, 0.0) }
            GradientStop { position: 0.5;  color: Qt.rgba(1, 1, 1, 0.26) }
            GradientStop { position: 1.0;  color: Qt.rgba(1, 1, 1, 0.0) }
        }
    }
}
