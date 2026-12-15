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
            height: 24

            Rectangle {
                id: accentBar
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                width: 3
                height: 13
                radius: 1.5
                color: TetrisConfig.accentBright
            }
            Text {
                anchors.left: accentBar.right
                anchors.leftMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                text: "关卡进度"
                color: TetrisConfig.textPrimary
                font.family: TetrisConfig.fontBody
                font.pixelSize: 13
                font.weight: Font.DemiBold
                font.letterSpacing: 0.8
            }

            Rectangle {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                width: 94
                height: 24
                radius: 12
                color: Qt.rgba(0.61, 0.53, 1.0, 0.12)
                border.width: 1
                border.color: Qt.rgba(0.61, 0.53, 1.0, 0.30)

                Text {
                    anchors.centerIn: parent
                    text: GameEngine.levelStageDisplay
                    color: TetrisConfig.accentBright
                    font.family: TetrisConfig.fontDisplay
                    font.pixelSize: 10
                    font.weight: Font.DemiBold
                    font.letterSpacing: 1.0
                }
            }
        }

        Item { width: 1; height: 12 }

        Item {
            width: parent.width
            height: 10

            Rectangle {
                id: levelTrack
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width
                height: 8
                radius: 4
                color: Qt.rgba(1, 1, 1, 0.075)
            }
            Rectangle {
                anchors.verticalCenter: levelTrack.verticalCenter
                width: levelTrack.width * GameEngine.levelProgress
                height: 8
                radius: 4
                clip: true
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0.0; color: TetrisConfig.accent }
                    GradientStop { position: 1.0; color: TetrisConfig.cyan }
                }

                Behavior on width {
                    NumberAnimation { duration: 260; easing.type: Easing.OutCubic }
                }
            }
        }

        Item { width: 1; height: 6 }

        Text {
            width: parent.width
            height: 17
            text: GameEngine.goalHint
            color: TetrisConfig.textSecondary
            font.family: TetrisConfig.fontBody
            font.pixelSize: 11
            font.letterSpacing: 0.3
            verticalAlignment: Text.AlignVCenter
        }

        Item { width: 1; height: 10 }

        Item {
            width: parent.width
            height: 17

            Text {
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                text: "全程进度"
                color: TetrisConfig.textMuted
                font.family: TetrisConfig.fontBody
                font.pixelSize: 10
                font.letterSpacing: 0.8
            }
            Text {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                text: GameEngine.linesGoalDisplay
                color: TetrisConfig.textSecondary
                font.family: TetrisConfig.fontDisplay
                font.pixelSize: 11
                font.letterSpacing: 0.8
            }
        }

        Item { width: 1; height: 6 }

        Item {
            width: parent.width
            height: 5

            Rectangle {
                id: totalTrack
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width
                height: 4
                radius: 2
                color: Qt.rgba(1, 1, 1, 0.07)
            }
            Rectangle {
                anchors.verticalCenter: totalTrack.verticalCenter
                width: totalTrack.width * GameEngine.totalProgress
                height: 4
                radius: 2
                clip: true
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0.0; color: TetrisConfig.cyan }
                    GradientStop { position: 1.0; color: TetrisConfig.gold }
                }

                Behavior on width {
                    NumberAnimation { duration: 300; easing.type: Easing.OutCubic }
                }
            }
        }
    }
}
