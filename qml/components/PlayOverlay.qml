import QtQuick
import TetrisConfig
import GameBackend 1.0

Item {
    id: root

    opacity: GameEngine.overlay !== 0 ? 1.0 : 0.0
    visible: opacity > 0

    Behavior on opacity {
        NumberAnimation { duration: 180; easing.type: Easing.OutCubic }
    }

    // Frosted veil over the playfield.
    Rectangle {
        anchors.fill: parent
        radius: 14
        color: Qt.rgba(0.025, 0.036, 0.074, 0.925)
        border.width: 1
        border.color: Qt.rgba(1, 1, 1, 0.07)

        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            gradient: Gradient {
                GradientStop { position: 0.0; color: Qt.rgba(0.43, 0.34, 0.95, 0.14) }
                GradientStop { position: 0.48; color: Qt.rgba(0.0, 0.0, 0.0, 0.0) }
                GradientStop { position: 1.0; color: Qt.rgba(0.16, 0.55, 0.66, 0.08) }
            }
        }
    }

    // Swallow input so clicks never reach whatever is behind the veil.
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        hoverEnabled: true
        onWheel: (wheel) => { wheel.accepted = true }
    }

    Column {
        anchors.centerIn: parent
        width: parent.width - 44
        spacing: 10

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 6

            Rectangle { width: 10; height: 10; radius: 3; color: TetrisConfig.cyan }
            Rectangle { width: 10; height: 10; radius: 3; color: TetrisConfig.accent }
            Rectangle { width: 10; height: 10; radius: 3; color: TetrisConfig.gold }
            Rectangle { width: 10; height: 10; radius: 3; color: TetrisConfig.danger }
        }

        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            width: badgeText.implicitWidth + 26
            height: 26
            radius: 13
            color: Qt.rgba(1, 1, 1, 0.055)
            border.width: 1
            border.color: GameEngine.gameWon ? Qt.rgba(1, 0.82, 0.40, 0.40)
                                             : Qt.rgba(0.33, 0.90, 0.96, 0.32)

            Text {
                id: badgeText
                anchors.centerIn: parent
                text: GameEngine.overlayBadge
                color: GameEngine.gameWon ? TetrisConfig.gold : TetrisConfig.cyan
                font.family: TetrisConfig.fontDisplay
                font.pixelSize: 10
                font.weight: Font.DemiBold
                font.letterSpacing: 1.3
            }
        }

        Item { width: 1; height: 3 }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: GameEngine.overlayTitle
            color: TetrisConfig.textPrimary
            font.family: TetrisConfig.fontBody
            font.pixelSize: 28
            font.weight: Font.Bold
            font.letterSpacing: 1.0
            wrapMode: Text.WordWrap
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: GameEngine.overlaySubtitle
            color: TetrisConfig.textSecondary
            font.family: TetrisConfig.fontBody
            font.pixelSize: 12
            lineHeight: 1.35
            wrapMode: Text.WordWrap
        }

        Item { width: 1; height: 2 }

        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 3
            visible: GameEngine.gameOver || GameEngine.gameWon

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: GameEngine.score.toLocaleString()
                color: GameEngine.gameWon ? TetrisConfig.gold : TetrisConfig.textPrimary
                font.family: TetrisConfig.fontDisplay
                font.pixelSize: 40
                font.weight: Font.Bold
                font.letterSpacing: 0.8
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "本局得分  ·  FINAL SCORE"
                color: TetrisConfig.textMuted
                font.family: TetrisConfig.fontDisplay
                font.pixelSize: 10
                font.letterSpacing: 1.2
            }
        }

        Item { width: 1; height: 4 }

        GameButton {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 196
            height: 46
            primary: true
            label: GameEngine.primaryLabel
            onClicked: GameEngine.primaryAction()
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: GameEngine.overlayKeyboardHint
            color: TetrisConfig.textMuted
            font.family: TetrisConfig.fontDisplay
            font.pixelSize: 10
            font.letterSpacing: 1.3
        }
    }
}
