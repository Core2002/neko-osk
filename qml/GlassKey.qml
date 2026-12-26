import QtQuick

Item {
    id: root

    property string label: ""
    property string altLabel: ""
    property bool isLetter: false
    property bool uppercase: false
    property bool active: false
    property bool repeatable: false
    property bool isDark: false
    property real fillScale: 1.0
    property int contrastMode: -1

    property color accentColor: "#3478f6"
    property color textColor: "#13243a"
    property color activeTextColor: "#ffffff"
    property real mainFontSize: 21
    property real altFontSize: 11

    signal activated()

    readonly property real keyRadius: Math.min(height * 0.28, 16)
    readonly property bool hovered: area.containsMouse
    readonly property bool pressed: area.pressed
    readonly property real effectiveFontSize: {
        if (root.isLetter) {
            return root.mainFontSize
        }
        if (root.label.length > 1) {
            return Math.max(6, root.mainFontSize * (root.label.length > 4 ? 0.72 : 0.80))
        }
        return root.mainFontSize
    }

    readonly property color resolvedTextColor: {
        if (root.active) {
            return root.activeTextColor
        }
        if (root.contrastMode === 1) {
            return "#f8fbff"
        }
        if (root.contrastMode === 0) {
            return "#07111f"
        }
        return root.textColor
    }
    readonly property color resolvedOutlineColor: {
        if (root.active) {
            return Qt.rgba(0, 0, 0, 0.80)
        }
        if (root.contrastMode === 1) {
            return Qt.rgba(0, 0, 0, 0.94)
        }
        if (root.contrastMode === 0) {
            return Qt.rgba(1, 1, 1, 0.96)
        }
        return root.isDark ? Qt.rgba(0, 0, 0, 0.88) : Qt.rgba(1, 1, 1, 0.92)
    }

    property bool didRepeat: false

    scale: pressed ? 0.955 : 1
    Behavior on scale {
        NumberAnimation { duration: 80; easing.type: Easing.OutCubic }
    }

    Rectangle {
        x: 0
        y: Math.min(3, root.height * 0.06)
        width: root.width
        height: root.height
        radius: root.keyRadius
        color: root.isDark
               ? Qt.rgba(0, 0, 0, 0.24 * root.fillScale)
               : Qt.rgba(0.02, 0.08, 0.18, 0.14 * root.fillScale)
    }

    Rectangle {
        id: body
        anchors.fill: parent
        radius: root.keyRadius
        gradient: Gradient {
            GradientStop {
                position: 0.0
                color: root.isDark ? Qt.rgba(0.20, 0.25, 0.36, 0.62 * root.fillScale)
                                   : Qt.rgba(0.95, 0.98, 1.0, 0.60 * root.fillScale)
            }
            GradientStop {
                position: 0.52
                color: root.isDark ? Qt.rgba(0.13, 0.17, 0.26, 0.48 * root.fillScale)
                                   : Qt.rgba(0.80, 0.90, 0.98, 0.38 * root.fillScale)
            }
            GradientStop {
                position: 1.0
                color: root.isDark ? Qt.rgba(0.10, 0.13, 0.22, 0.52 * root.fillScale)
                                   : Qt.rgba(0.68, 0.82, 0.96, 0.30 * root.fillScale)
            }
        }
        border.width: 1
        border.color: root.isDark ? Qt.rgba(1, 1, 1, 0.30) : Qt.rgba(1, 1, 1, 0.84)
    }

    // Modifier / special keys get a slightly cooler tint so the letter keys
    // remain the visual focus.
    Rectangle {
        anchors.fill: body
        radius: body.radius
        color: root.isDark ? Qt.rgba(0, 0, 0, 1) : Qt.rgba(0.20, 0.36, 0.62, 1)
        opacity: root.label.length > 1 && !root.isLetter
                 ? (root.isDark ? 0.10 : 0.05) * root.fillScale : 0.0
    }

    Rectangle {
        anchors.fill: body
        radius: body.radius
        color: "white"
        opacity: root.hovered && !root.active ? (root.isDark ? 0.07 : 0.13) : 0.0
        Behavior on opacity { NumberAnimation { duration: 100 } }
    }

    Rectangle {
        id: activeOverlay
        anchors.fill: body
        radius: body.radius
        color: root.accentColor
        opacity: root.active ? 0.88 : 0.0
        Behavior on opacity { NumberAnimation { duration: 130; easing.type: Easing.OutCubic } }
    }

    Rectangle {
        anchors.fill: body
        radius: body.radius
        color: "white"
        opacity: root.pressed ? 0.16 : 0.0
        Behavior on opacity { NumberAnimation { duration: 70 } }
    }

    // A soft specular highlight along the top edge of the key.
    Rectangle {
        x: 2
        y: 2
        width: body.width - 4
        height: Math.min(16, body.height * 0.32)
        topLeftRadius: Math.max(0, body.radius - 3)
        topRightRadius: Math.max(0, body.radius - 3)
        bottomLeftRadius: 0
        bottomRightRadius: 0
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, root.isDark ? 0.14 : 0.30) }
            GradientStop { position: 1.0; color: Qt.rgba(1, 1, 1, 0.0) }
        }
    }

    Rectangle {
        x: Math.min(10, body.width * 0.16)
        y: body.height - 1.5
        width: body.width - x * 2
        height: 1
        radius: 0.5
        color: root.isDark ? Qt.rgba(1, 1, 1, 0.045) : Qt.rgba(0.04, 0.14, 0.28, 0.10)
    }

    Text {
        visible: root.altLabel.length > 0
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.leftMargin: Math.min(8, root.width * 0.12)
        anchors.topMargin: Math.min(5, root.height * 0.14)
        text: root.altLabel
        color: root.resolvedTextColor
        style: Text.Outline
        styleColor: root.resolvedOutlineColor
        opacity: root.active ? 0.86
                 : (root.contrastMode >= 0 ? 0.80 : (root.isDark ? 0.68 : 0.62))
        font.family: "Noto Sans CJK SC"
        font.pixelSize: root.altFontSize
        font.weight: Font.Medium
        horizontalAlignment: Text.AlignLeft
    }

    Text {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: root.altLabel.length > 0
                                      ? Math.min(3, root.height * 0.06) : 0
        text: root.isLetter
              ? (root.uppercase ? root.label.toUpperCase() : root.label.toLowerCase())
              : root.label
        color: root.resolvedTextColor
        style: Text.Outline
        styleColor: root.resolvedOutlineColor
        font.family: "Noto Sans CJK SC"
        font.pixelSize: root.effectiveFontSize
        font.weight: Font.DemiBold
        horizontalAlignment: Text.AlignHCenter
        Behavior on color { ColorAnimation { duration: 110 } }
    }

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton
        preventStealing: true
        cursorShape: Qt.PointingHandCursor

        onPressed: {
            if (root.repeatable) {
                root.didRepeat = false
                holdTimer.restart()
            }
        }
        onReleased: {
            holdTimer.stop()
            repeatTimer.stop()
            if (root.repeatable) {
                if (!root.didRepeat && containsMouse) {
                    root.activated()
                }
                root.didRepeat = false
            }
        }
        onClicked: {
            if (!root.repeatable) {
                root.activated()
            }
        }
        onCanceled: {
            holdTimer.stop()
            repeatTimer.stop()
            root.didRepeat = false
        }
    }

    Timer {
        id: holdTimer
        interval: 430
        repeat: false
        onTriggered: {
            root.didRepeat = true
            root.activated()
            repeatTimer.start()
        }
    }

    Timer {
        id: repeatTimer
        interval: 55
        repeat: true
        onTriggered: root.activated()
    }
}
