import QtQuick
import TetrisConfig
import GameBackend 1.0

Item {
    id: root

    SurfaceCard { anchors.fill: parent }

    Column {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 0

        Item {
            width: parent.width
            height: 18

            Rectangle {
                id: accentBar
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                width: 3
                height: 12
                radius: 1.5
                color: TetrisConfig.gold
            }
            Text {
                anchors.left: accentBar.right
                anchors.leftMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                text: "本局得分"
                color: TetrisConfig.textSecondary
                font.family: TetrisConfig.fontBody
                font.pixelSize: 11
                font.letterSpacing: 1.0
            }
            Text {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                text: "SCORE"
                color: TetrisConfig.textMuted
                font.family: TetrisConfig.fontDisplay
                font.pixelSize: 10
                font.letterSpacing: 1.8
            }
        }

        Item {
            width: parent.width
            height: 62

            Text {
                anchors.fill: parent
                text: GameEngine.score.toLocaleString()
                color: TetrisConfig.textPrimary
                font.family: TetrisConfig.fontDisplay
                font.pixelSize: 46
                font.weight: Font.Bold
                font.letterSpacing: 0.5
                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignLeft
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 26
                maximumLineCount: 1
            }
        }

        Item {
            width: parent.width
            height: 20

            Row {
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                spacing: 7

                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 6
                    height: 6
                    radius: 1
                    rotation: 45
                    color: TetrisConfig.gold
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: "最高分"
                    color: TetrisConfig.textMuted
                    font.family: TetrisConfig.fontBody
                    font.pixelSize: 11
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: GameEngine.bestScore.toLocaleString()
                    color: TetrisConfig.gold
                    font.family: TetrisConfig.fontDisplay
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    font.letterSpacing: 0.5
                }
            }
        }

        Item { width: 1; height: 10 }

        Rectangle {
            width: parent.width
            height: 1
            color: Qt.rgba(1, 1, 1, 0.075)
        }

        Item { width: 1; height: 12 }

        Item {
            width: parent.width
            height: 58

            Item {
                x: 0
                width: 82
                height: parent.height
                Text {
                    anchors.left: parent.left
                    anchors.top: parent.top
                    text: "等级"
                    color: TetrisConfig.textMuted
                    font.family: TetrisConfig.fontBody
                    font.pixelSize: 10
                    font.letterSpacing: 0.8
                }
                Text {
                    anchors.left: parent.left
                    anchors.bottom: parent.bottom
                    text: GameEngine.levelDisplay
                    color: TetrisConfig.accentBright
                    font.family: TetrisConfig.fontDisplay
                    font.pixelSize: 24
                    font.weight: Font.DemiBold
                }
            }

            Rectangle {
                x: 84
                anchors.verticalCenter: parent.verticalCenter
                width: 1
                height: 36
                color: Qt.rgba(1, 1, 1, 0.07)
            }

            Item {
                x: 96
                width: 82
                height: parent.height
                Text {
                    anchors.left: parent.left
                    anchors.top: parent.top
                    text: "消行"
                    color: TetrisConfig.textMuted
                    font.family: TetrisConfig.fontBody
                    font.pixelSize: 10
                    font.letterSpacing: 0.8
                }
                Text {
                    anchors.left: parent.left
                    anchors.bottom: parent.bottom
                    text: GameEngine.linesCountDisplay
                    color: TetrisConfig.textPrimary
                    font.family: TetrisConfig.fontDisplay
                    font.pixelSize: 24
                    font.weight: Font.DemiBold
                }
            }

            Rectangle {
                x: 178
                anchors.verticalCenter: parent.verticalCenter
                width: 1
                height: 36
                color: Qt.rgba(1, 1, 1, 0.07)
            }

            Item {
                x: 190
                width: parent.width - x
                height: parent.height
                Text {
                    anchors.left: parent.left
                    anchors.top: parent.top
                    text: "重力"
                    color: TetrisConfig.textMuted
                    font.family: TetrisConfig.fontBody
                    font.pixelSize: 10
                    font.letterSpacing: 0.8
                }
                Text {
                    anchors.left: parent.left
                    anchors.bottom: parent.bottom
                    text: GameEngine.speedValue
                    color: TetrisConfig.cyan
                    font.family: TetrisConfig.fontDisplay
                    font.pixelSize: 24
                    font.weight: Font.DemiBold
                }
            }
        }

        Item { width: 1; height: 8 }

        Item {
            width: parent.width
            height: 20

            Text {
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                text: "先铺平，再追求四连。"
                color: TetrisConfig.textMuted
                font.family: TetrisConfig.fontBody
                font.pixelSize: 10
                font.letterSpacing: 0.3
                opacity: 0.9
            }
        }
    }
}
