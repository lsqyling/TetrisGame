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

        GameButton {
            width: parent.width
            height: 46
            label: GameEngine.primaryLabel
            primary: true
            onClicked: GameEngine.primaryAction()
        }

        Item { width: 1; height: 8 }

        GameButton {
            width: parent.width
            height: 36
            label: "重新开始"
            compact: true
            enabled: !GameEngine.ready
            onClicked: GameEngine.startGame()
        }

        Item { width: 1; height: 10 }

        Item {
            width: parent.width
            height: 16

            Text {
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                text: "音量"
                color: TetrisConfig.textMuted
                font.family: TetrisConfig.fontBody
                font.pixelSize: 10
                font.letterSpacing: 0.8
            }
            Text {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                text: "AUDIO MIX"
                color: TetrisConfig.textMuted
                font.family: TetrisConfig.fontDisplay
                font.pixelSize: 9
                font.letterSpacing: 1.3
            }
        }

        Item { width: 1; height: 4 }

        Item {
            width: parent.width
            height: 28

            Text {
                id: bgmLabel
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                width: 28
                text: "BGM"
                color: AudioEngine.musicEnabled ? TetrisConfig.textSecondary : TetrisConfig.textMuted
                font.family: TetrisConfig.fontDisplay
                font.pixelSize: 10
                font.weight: Font.DemiBold
                font.letterSpacing: 0.8
            }

            VolumeSlider {
                anchors.left: bgmLabel.right
                anchors.leftMargin: 8
                anchors.right: bgmPercent.left
                anchors.rightMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                height: 26
                value: AudioEngine.musicVolume
                fillColor: TetrisConfig.accentBright
                onMoved: (newValue) => AudioEngine.musicVolume = newValue
            }

            Text {
                id: bgmPercent
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                width: 38
                horizontalAlignment: Text.AlignRight
                text: Math.round(AudioEngine.musicVolume * 100) + "%"
                color: AudioEngine.musicEnabled ? TetrisConfig.textSecondary : TetrisConfig.textMuted
                font.family: TetrisConfig.fontDisplay
                font.pixelSize: 10
                font.letterSpacing: 0.4
            }
        }

        Item { width: 1; height: 2 }

        Item {
            width: parent.width
            height: 28

            Text {
                id: sfxLabel
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                width: 28
                text: "SFX"
                color: AudioEngine.sfxEnabled ? TetrisConfig.textSecondary : TetrisConfig.textMuted
                font.family: TetrisConfig.fontDisplay
                font.pixelSize: 10
                font.weight: Font.DemiBold
                font.letterSpacing: 0.8
            }

            VolumeSlider {
                anchors.left: sfxLabel.right
                anchors.leftMargin: 8
                anchors.right: sfxPercent.left
                anchors.rightMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                height: 26
                value: AudioEngine.sfxVolume
                fillColor: TetrisConfig.gold
                onMoved: (newValue) => AudioEngine.sfxVolume = newValue
            }

            Text {
                id: sfxPercent
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                width: 38
                horizontalAlignment: Text.AlignRight
                text: Math.round(AudioEngine.sfxVolume * 100) + "%"
                color: AudioEngine.sfxEnabled ? TetrisConfig.textSecondary : TetrisConfig.textMuted
                font.family: TetrisConfig.fontDisplay
                font.pixelSize: 10
                font.letterSpacing: 0.4
            }
        }
    }
}
