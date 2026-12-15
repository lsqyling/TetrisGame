import QtQuick
import TetrisConfig
import GameBackend 1.0

// Three classic themes. Each chip is a one-click selection and is also
// reachable from the keyboard with 1 / 2 / 3.
Row {
    id: root
    spacing: 4

    Repeater {
        model: AudioEngine.musicTrackNames

        Rectangle {
            id: chip
            required property string modelData
            required property int index

            readonly property bool selected: AudioEngine.musicTrack === chip.index

            width: index === 0 ? 70 : 82
            height: 30
            radius: 15
            color: selected
                   ? Qt.rgba(0.61, 0.53, 1.0, 0.26)
                   : (hoverArea.containsMouse ? Qt.rgba(1, 1, 1, 0.075)
                                              : Qt.rgba(1, 1, 1, 0.025))
            border.width: 1
            border.color: selected
                          ? Qt.rgba(0.74, 0.67, 1.0, 0.52)
                          : Qt.rgba(1, 1, 1, 0.07)

            Behavior on color {
                ColorAnimation { duration: 140 }
            }
            Behavior on border.color {
                ColorAnimation { duration: 140 }
            }

            Text {
                anchors.centerIn: parent
                text: chip.modelData
                color: chip.selected ? TetrisConfig.textPrimary : TetrisConfig.textSecondary
                font.family: TetrisConfig.fontBody
                font.pixelSize: 10
                font.weight: chip.selected ? Font.DemiBold : Font.Medium
                font.letterSpacing: 0.4
            }

            MouseArea {
                id: hoverArea
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: AudioEngine.musicTrack = chip.index
            }
        }
    }
}
