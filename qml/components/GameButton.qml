import QtQuick
import TetrisConfig

Rectangle {
    id: btn

    property string label: ""
    property bool primary: false
    property bool compact: false
    property bool danger: false
    signal clicked()

    readonly property bool hovered: area.containsMouse
    readonly property color topColor: {
        if (!enabled) return Qt.rgba(1, 1, 1, 0.045);
        if (primary) {
            if (area.pressed) return "#6E5BDF";
            return area.containsMouse ? "#B8AAFF" : "#9E8BFF";
        }
        if (danger) return area.containsMouse ? Qt.rgba(1, 0.42, 0.54, 0.20) : Qt.rgba(1, 0.42, 0.54, 0.09);
        if (area.pressed) return Qt.rgba(1, 1, 1, 0.08);
        return area.containsMouse ? Qt.rgba(1, 1, 1, 0.105) : Qt.rgba(1, 1, 1, 0.055);
    }
    readonly property color bottomColor: {
        if (!enabled) return Qt.rgba(1, 1, 1, 0.025);
        if (primary) return area.pressed ? "#5A47C8" : area.containsMouse ? "#8D79FF" : "#7B66F0";
        if (danger) return area.containsMouse ? Qt.rgba(1, 0.34, 0.46, 0.11) : Qt.rgba(1, 0.34, 0.46, 0.045);
        return area.containsMouse ? Qt.rgba(1, 1, 1, 0.065) : Qt.rgba(1, 1, 1, 0.03);
    }

    implicitHeight: compact ? 38 : 48
    radius: 12
    opacity: enabled ? 1.0 : 0.56
    gradient: Gradient {
        GradientStop { position: 0.0; color: btn.topColor }
        GradientStop { position: 1.0; color: btn.bottomColor }
    }
    border.width: 1
    border.color: {
        if (!enabled) return Qt.rgba(1, 1, 1, 0.045);
        if (primary) return Qt.rgba(0.85, 0.80, 1.0, 0.58);
        if (danger) return Qt.rgba(1.0, 0.48, 0.58, 0.30);
        return Qt.rgba(1, 1, 1, 0.13);
    }
    scale: enabled && area.pressed ? 0.985 : (enabled && area.containsMouse ? 1.012 : 1.0)

    Behavior on scale {
        NumberAnimation { duration: 95; easing.type: Easing.OutCubic }
    }

    Rectangle {
        visible: btn.primary && btn.enabled
        anchors.top: parent.top
        anchors.topMargin: 1
        anchors.horizontalCenter: parent.horizontalCenter
        width: parent.width * 0.58
        height: 1
        radius: 0.5
        color: Qt.rgba(1, 1, 1, 0.36)
    }

    Text {
        anchors.centerIn: parent
        text: btn.label
        color: !btn.enabled ? TetrisConfig.textMuted
                            : (btn.primary ? "#FFFFFF" : TetrisConfig.textPrimary)
        font.family: TetrisConfig.fontBody
        font.pixelSize: btn.compact ? 12 : 14
        font.weight: Font.DemiBold
        font.letterSpacing: btn.primary ? 1.0 : 0.4
    }

    MouseArea {
        id: area
        anchors.fill: parent
        enabled: btn.enabled
        hoverEnabled: true
        cursorShape: btn.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: btn.clicked()
    }
}
