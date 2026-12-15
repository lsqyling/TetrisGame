import QtQuick
import TetrisConfig

Rectangle {
    id: root

    property string glyph: "−"
    property bool danger: false
    signal clicked()

    width: 32
    height: 32
    radius: 16
    color: hoverArea.containsMouse
           ? (root.danger ? Qt.rgba(1.0, 0.36, 0.47, 0.92) : Qt.rgba(1, 1, 1, 0.11))
           : Qt.rgba(1, 1, 1, 0.035)
    border.width: 1
    border.color: hoverArea.containsMouse
                  ? (root.danger ? Qt.rgba(1.0, 0.55, 0.62, 0.5) : Qt.rgba(1, 1, 1, 0.16))
                  : Qt.rgba(1, 1, 1, 0.06)

    Behavior on color {
        ColorAnimation { duration: 130 }
    }

    Text {
        anchors.centerIn: parent
        text: root.glyph
        color: root.danger && hoverArea.containsMouse ? "#FFFFFF" : TetrisConfig.textSecondary
        font.family: "Segoe UI Symbol"
        font.pixelSize: 16
    }

    MouseArea {
        id: hoverArea
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
