import QtQuick
import QtQuick.Window
import TetrisConfig
import GameBackend 1.0

Window {
    id: root

    visible: true
    title: qsTr("TETRIS · 方块远征")
    flags: Qt.FramelessWindowHint | Qt.Window
    width: TetrisConfig.windowW
    height: TetrisConfig.windowH
    minimumWidth: width
    maximumWidth: width
    minimumHeight: height
    maximumHeight: height
    color: TetrisConfig.bgColor

    Item {
        id: content
        anchors.fill: parent
        focus: true

        Component.onCompleted: content.forceActiveFocus()

        // C++-painted static night-sky backdrop. No per-frame Canvas loop.
        BackdropView {
            anchors.fill: parent
            z: 0
        }

        // Drag the frameless window from any area not occupied by a control.
        MouseArea {
            anchors.fill: parent
            z: 0
            acceptedButtons: Qt.LeftButton
            onPressed: root.startSystemMove()
        }

        GamePage {
            anchors.fill: parent
            z: 1
        }

        // Always-visible native window controls, top-right.
        Row {
            z: 10
            anchors.top: parent.top
            anchors.topMargin: 18
            anchors.right: parent.right
            anchors.rightMargin: 18
            spacing: 6

            WindowButton {
                glyph: "−"
                onClicked: root.showMinimized()
            }
            WindowButton {
                glyph: "×"
                danger: true
                onClicked: root.close()
            }
        }

        Keys.onPressed: (event) => {
            // C++ owns DAS/ARR, so key-repeat events must never trigger another
            // rotation, hard drop or hold. Accept all to stop focus navigation.
            if (event.isAutoRepeat) {
                event.accepted = true;
                return;
            }

            switch (event.key) {
            case Qt.Key_Left:
            case Qt.Key_A:
            case Qt.Key_H:
                GameEngine.setLeftHeld(true);
                event.accepted = true;
                break;
            case Qt.Key_Right:
            case Qt.Key_D:
            case Qt.Key_L:
                GameEngine.setRightHeld(true);
                event.accepted = true;
                break;
            case Qt.Key_Down:
            case Qt.Key_S:
            case Qt.Key_J:
                GameEngine.setSoftDropHeld(true);
                event.accepted = true;
                break;
            case Qt.Key_Up:
            case Qt.Key_X:
            case Qt.Key_W:
            case Qt.Key_Space:
                GameEngine.rotateClockwise();
                event.accepted = true;
                break;
            case Qt.Key_Z:
            case Qt.Key_Control:
                GameEngine.rotateCounterClockwise();
                event.accepted = true;
                break;
            case Qt.Key_Return:
            case Qt.Key_Enter:
                if (GameEngine.playing)
                    GameEngine.hardDrop();
                else
                    GameEngine.primaryAction();
                event.accepted = true;
                break;
            case Qt.Key_C:
            case Qt.Key_Shift:
                GameEngine.holdPiece();
                event.accepted = true;
                break;
            case Qt.Key_P:
            case Qt.Key_Escape:
                if (GameEngine.playing || GameEngine.paused)
                    GameEngine.togglePause();
                event.accepted = true;
                break;
            case Qt.Key_M:
                AudioEngine.setMusicEnabled(!AudioEngine.musicEnabled);
                event.accepted = true;
                break;
            case Qt.Key_1:
                AudioEngine.musicTrack = 0;
                event.accepted = true;
                break;
            case Qt.Key_2:
                AudioEngine.musicTrack = 1;
                event.accepted = true;
                break;
            case Qt.Key_3:
                AudioEngine.musicTrack = 2;
                event.accepted = true;
                break;
            case Qt.Key_R:
                if (!GameEngine.ready)
                    GameEngine.startGame();
                event.accepted = true;
                break;
            default:
                break;
            }
        }

        Keys.onReleased: (event) => {
            switch (event.key) {
            case Qt.Key_Left:
            case Qt.Key_A:
            case Qt.Key_H:
                GameEngine.setLeftHeld(false);
                event.accepted = true;
                break;
            case Qt.Key_Right:
            case Qt.Key_D:
            case Qt.Key_L:
                GameEngine.setRightHeld(false);
                event.accepted = true;
                break;
            case Qt.Key_Down:
            case Qt.Key_S:
            case Qt.Key_J:
                GameEngine.setSoftDropHeld(false);
                event.accepted = true;
                break;
            default:
                break;
            }
        }
    }

    onActiveChanged: {
        if (root.active) {
            content.forceActiveFocus();
        } else {
            // Never leave a direction or soft-drop held when focus is lost.
            GameEngine.releaseAllInputs();
        }
    }

    Connections {
        target: GameEngine
        function onPhaseChanged() {
            content.forceActiveFocus();
        }
    }
}
