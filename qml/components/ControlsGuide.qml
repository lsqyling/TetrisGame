import QtQuick
import TetrisConfig

Item {
    id: root

    SurfaceCard { anchors.fill: parent }

    Column {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 6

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
                color: TetrisConfig.accentBright
            }
            Text {
                anchors.left: accentBar.right
                anchors.leftMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                text: "操作指南"
                color: TetrisConfig.textPrimary
                font.family: TetrisConfig.fontBody
                font.pixelSize: 13
                font.weight: Font.DemiBold
                font.letterSpacing: 0.8
            }
            Text {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                text: "KEYS"
                color: TetrisConfig.textMuted
                font.family: TetrisConfig.fontDisplay
                font.pixelSize: 10
                font.letterSpacing: 1.8
            }
        }

        Column {
            width: parent.width
            spacing: 2

            Repeater {
                model: [
                    { keys: "←  →", action: "左右移动" },
                    { keys: "↑ / 空格", action: "顺时针旋转" },
                    { keys: "Z", action: "逆时针旋转" },
                    { keys: "Enter", action: "硬降" },
                    { keys: "C / Shift", action: "暂存方块" },
                    { keys: "P / Esc", action: "暂停 / 继续" },
                    { keys: "M", action: "音乐 / 1·2·3 切歌" }
                ]

                Row {
                    id: itemRow
                    required property var modelData
                    spacing: 10

                    KeyLabel {
                        anchors.verticalCenter: parent.verticalCenter
                        text: itemRow.modelData.keys
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: itemRow.modelData.action
                        color: TetrisConfig.textSecondary
                        font.family: TetrisConfig.fontBody
                        font.pixelSize: 12
                    }
                }
            }
        }
    }
}
