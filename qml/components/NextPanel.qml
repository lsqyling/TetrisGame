import QtQuick
import TetrisConfig
import GameBackend 1.0

Item {
    id: root

    SurfaceCard { anchors.fill: parent }

    Column {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 8

        Item {
            width: parent.width
            height: 22

            Rectangle {
                id: accentBar
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                width: 3
                height: 14
                radius: 1.5
                color: TetrisConfig.cyan
            }
            Text {
                anchors.left: accentBar.right
                anchors.leftMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                text: "下一个"
                color: TetrisConfig.textPrimary
                font.family: TetrisConfig.fontBody
                font.pixelSize: 13
                font.weight: Font.DemiBold
                font.letterSpacing: 0.8
            }
            Text {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                text: "NEXT"
                color: TetrisConfig.textMuted
                font.family: TetrisConfig.fontDisplay
                font.pixelSize: 10
                font.letterSpacing: 1.8
            }
        }

        PiecePreviewView {
            width: parent.width
            height: 160
            engine: GameEngine
            mode: 0
        }
    }
}
