import QtQuick
import TetrisConfig
import GameBackend 1.0

// Composition only: three rails, header/footer and the animated notice pill.
// All board, preview, ghost, flash and backdrop pixels are drawn in C++.
Item {
    id: page

    // ---------------------------------------------------------------
    // Brand / header
    // ---------------------------------------------------------------
    Row {
        id: brand
        anchors.left: parent.left
        anchors.leftMargin: 48
        anchors.top: parent.top
        anchors.topMargin: 20
        spacing: 12

        Item {
            width: 42
            height: 40

            Rectangle { x: 14; y: 0;  width: 14; height: 14; radius: 4; color: TetrisConfig.cyan }
            Rectangle { x: 0;  y: 13; width: 14; height: 14; radius: 4; color: TetrisConfig.accent }
            Rectangle { x: 14; y: 13; width: 14; height: 14; radius: 4; color: TetrisConfig.gold }
            Rectangle { x: 28; y: 13; width: 14; height: 14; radius: 4; color: TetrisConfig.danger }
        }

        Column {
            anchors.verticalCenter: parent.verticalCenter
            spacing: 1

            Text {
                text: "TETRIS"
                color: TetrisConfig.textPrimary
                font.family: TetrisConfig.fontDisplay
                font.pixelSize: 29
                font.weight: Font.Bold
                font.letterSpacing: 4.6
            }
            Text {
                text: "方块远征  ·  LEVEL QUEST"
                color: TetrisConfig.textMuted
                font.family: TetrisConfig.fontBody
                font.pixelSize: 10
                font.letterSpacing: 1.5
            }
        }
    }

    // Selectable classic themes; also mapped to keys 1 / 2 / 3.
    TrackSelector {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: 33
    }

    // Audio preferences sit beside the native window controls.
    Row {
        anchors.right: parent.right
        anchors.rightMargin: 126
        anchors.top: parent.top
        anchors.topMargin: 30
        spacing: 8

        AudioToggle {
            label: "BGM"
            active: AudioEngine.musicEnabled
            onToggled: AudioEngine.setMusicEnabled(!AudioEngine.musicEnabled)
        }
        AudioToggle {
            label: "SFX"
            active: AudioEngine.sfxEnabled
            onToggled: AudioEngine.setSfxEnabled(!AudioEngine.sfxEnabled)
        }
    }

    // ---------------------------------------------------------------
    // Main rails: 272 + 356 + 300 with 24 px gutters = 976 px
    // ---------------------------------------------------------------
    Row {
        id: mainLayout
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: 96
        spacing: 24

        Column {
            width: 272
            height: 660
            spacing: 16

            NextPanel { width: parent.width; height: 230 }
            HoldPanel { width: parent.width; height: 140 }
            ControlsGuide { width: parent.width; height: 258 }
        }

        Item {
            id: boardStage
            width: 356
            height: 660

            // Halo + glass frame behind the custom-painted playfield.
            Rectangle {
                anchors.fill: boardCard
                anchors.margins: -6
                radius: 28
                color: "transparent"
                border.width: 1
                border.color: Qt.rgba(0.48, 0.72, 1.0, 0.085)
            }

            SurfaceCard {
                id: boardCard
                anchors.fill: parent
                radius: 22
                border.color: Qt.rgba(0.56, 0.65, 1.0, 0.14)
            }

            BoardView {
                id: boardView
                anchors.centerIn: parent
                width: 310
                height: 620
                engine: GameEngine
            }

            PlayOverlay {
                anchors.fill: boardView
            }

            // Clear / level-up / hold feedback, purely presentation.
            Rectangle {
                id: toast
                z: 6
                anchors.top: boardView.top
                anchors.topMargin: -38
                anchors.horizontalCenter: boardView.horizontalCenter
                width: Math.min(boardView.width - 28, toastText.implicitWidth + 34)
                height: 32
                radius: 16
                opacity: 0
                visible: opacity > 0
                color: Qt.rgba(0.035, 0.055, 0.11, 0.95)
                border.width: 1
                border.color: GameEngine.noticeKind === 2
                              ? Qt.rgba(1.0, 0.82, 0.40, 0.58)
                              : Qt.rgba(0.33, 0.90, 0.96, 0.42)

                Text {
                    id: toastText
                    anchors.centerIn: parent
                    text: GameEngine.notice
                    color: GameEngine.noticeKind === 2
                           ? TetrisConfig.gold
                           : (GameEngine.noticeKind === 1 ? "#D8F9FF" : TetrisConfig.textPrimary)
                    font.family: TetrisConfig.fontBody
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                    font.letterSpacing: 0.5
                }
            }

            SequentialAnimation {
                id: toastAnim
                running: false

                NumberAnimation {
                    target: toast
                    property: "opacity"
                    from: 0.0
                    to: 1.0
                    duration: 130
                    easing.type: Easing.OutCubic
                }
                PauseAnimation { duration: 900 }
                NumberAnimation {
                    target: toast
                    property: "opacity"
                    to: 0.0
                    duration: 280
                    easing.type: Easing.InCubic
                }
            }

            Connections {
                target: GameEngine
                function onNoticeChanged() {
                    if (GameEngine.notice.length > 0)
                        toastAnim.restart();
                }
            }
        }

        Column {
            width: 300
            height: 660
            spacing: 16

            StatsPanel { width: parent.width; height: 252 }
            ProgressPanel { width: parent.width; height: 148 }
            ActionPanel { width: parent.width; height: 228 }
        }
    }

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 10
        text: "7-BAG  ·  SRS  ·  HOLD  ·  15 STAGES  ·  150 LINES"
        color: TetrisConfig.textMuted
        font.family: TetrisConfig.fontDisplay
        font.pixelSize: 10
        font.letterSpacing: 1.7
        opacity: 0.72
    }
}
