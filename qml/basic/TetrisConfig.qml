pragma Singleton

import QtQuick

// Visual tokens only. Gameplay timings, derived text and progress maths live
// in C++, keeping QML purely about layout and transitions.
QtObject {
    readonly property color bgColor:        "#070A17"
    readonly property color panelBg:        Qt.rgba(0.060, 0.084, 0.158, 0.88)
    readonly property color panelBorder:    Qt.rgba(1, 1, 1, 0.075)
    readonly property color textPrimary:    "#F2F5FF"
    readonly property color textSecondary:  "#A0ADCC"
    readonly property color textMuted:      "#687596"

    readonly property color accent:         "#9B86FF"
    readonly property color accentBright:   "#C8BBFF"
    readonly property color cyan:           "#54E5F5"
    readonly property color gold:           "#FFD166"
    readonly property color danger:         "#FF6B8A"
    readonly property color success:        "#58E0A4"

    readonly property string fontDisplay:   "Bahnschrift"
    readonly property string fontBody:      "Microsoft YaHei UI"

    readonly property int windowW: 1200
    // 810 logical px also fits a 1080p display at 125% Windows scaling.
    readonly property int windowH: 810
}
