import QtQuick
import TetrisConfig

Rectangle {
    id: root

    property string label: "BGM"
    property bool active: true
    signal toggled()

    width: 64
    height: 34
    radius: 17
    color: root.active ? Qt.rgba(0.33, 0.90, 0.96, 0.105)
                       : Qt.rgba(1, 1, 1, 0.025)
    border.width: 1
    border.color: root.active ? Qt.rgba(0.33, 0.90, 0.96, 0.36)
                              : Qt.rgba(1, 1, 1, 0.075)
    scale: area.pressed ? 0.96 : 1.0

    Behavior on color {
        ColorAnimation { duration: 150 }
    }
    Behavior on border.color {
        ColorAnimation { duration: 150 }
    }
    Behavior on scale {
        NumberAnimation { duration: 90; easing.type: Easing.OutCubic }
    }

    Row {
        anchors.centerIn: parent
        spacing: 6

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 6
            height: 6
            radius: 3
            color: root.active ? TetrisConfig.cyan : TetrisConfig.textMuted
            opacity: root.active ? 1.0 : 0.55

            Behavior on color {
                ColorAnimation { duration: 150 }
            }
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: root.label
            color: root.active ? TetrisConfig.textPrimary : TetrisConfig.textMuted
            font.family: TetrisConfig.fontDisplay
            font.pixelSize: 11
            font.weight: Font.DemiBold
            font.letterSpacing: 1.2
        }
    }

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.toggled()
    }
}
