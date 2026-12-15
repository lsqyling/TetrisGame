import QtQuick
import TetrisConfig

Rectangle {
    property string text: ""

    width: 78
    height: 25
    radius: 6
    color: Qt.rgba(1, 1, 1, 0.055)
    border.width: 1
    border.color: Qt.rgba(1, 1, 1, 0.105)

    Text {
        anchors.centerIn: parent
        text: parent.text
        color: TetrisConfig.textSecondary
        font.family: TetrisConfig.fontBody
        font.pixelSize: 11
        font.weight: Font.Medium
    }
}
