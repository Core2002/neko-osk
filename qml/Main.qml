import QtQuick
import QtQuick.Window

Window {
    id: root

    visible: false
    title: "Neko OSK"
    width: Math.round(Math.max(560, baseWindowWidth * (halfSize ? 0.5 : 1.0)))
    height: computedHeight
    color: "transparent"
    flags: Qt.FramelessWindowHint | Qt.WindowDoesNotAcceptFocus

    // ---------------------------------------------------------------- theme
    readonly property bool isDark: backend.darkMode
    readonly property bool ambientMotion: backend.ambientMotion
    readonly property bool halfSize: backend.halfSize
    readonly property bool fullKeys: backend.fullKeys
    readonly property real glassOpacity: backend.glassOpacity
    readonly property bool physicalRefraction: backend.physicalRefraction
    readonly property real glassFillScale: glassOpacity
                                            * (physicalRefraction ? 0.28 : 1.0)
    readonly property color accent: "#2f7df6"
    readonly property color textColor: isDark ? "#f3f8ff" : "#13243a"
    readonly property color keyTextColor: isDark ? "#f3f8ff" : "#13243a"
    readonly property color keyActiveTextColor: "#ffffff"
    readonly property color adaptiveLightTextColor: "#f8fbff"
    readonly property color adaptiveDarkTextColor: "#07111f"
    readonly property color adaptiveLightTextOutlineColor: Qt.rgba(0, 0, 0, 0.94)
    readonly property color adaptiveDarkTextOutlineColor: Qt.rgba(1, 1, 1, 0.96)

    // ---------------------------------------------------------------- layout
    readonly property int sidePad: 18
    readonly property int topPad: halfSize ? 6 : 12
    readonly property int bottomPad: halfSize ? 6 : 12
    readonly property int headerHeight: 26
    readonly property int headerGap: halfSize ? 4 : 8
    readonly property real rowGap: halfSize ? 3.5 : 7
    readonly property real keyGap: halfSize ? 3.5 : 7
    readonly property real panelRadius: 30
    readonly property int layoutColumns: fullKeys ? 23 : 15
    readonly property int layoutRows: fullKeys ? 6 : 5
    readonly property real baseWindowWidth: fullKeys
        ? Math.min(1320, Math.max(760, Screen.width - 32))
        : Math.min(1120, Math.max(700, Screen.width - 48))

    readonly property real contentWidth: width - sidePad * 2
    readonly property real unitWidth: (contentWidth - keyGap * (layoutColumns - 1)) / layoutColumns
    readonly property real rowHeight: unitWidth * 0.86
    readonly property real keysAreaHeight: layoutRows * rowHeight + (layoutRows - 1) * rowGap
    readonly property int computedHeight: Math.ceil(
        topPad + headerHeight + headerGap + keysAreaHeight + bottomPad)
    readonly property real keyMainFontSize: Math.max(7, unitWidth * 0.34)
    readonly property real keyAltFontSize: Math.max(5, unitWidth * 0.18)

    // ------------------------------------------------------------- modifiers
    property bool shiftLatched: false
    property bool ctrlLatched: false
    property bool altLatched: false
    property bool metaLatched: false
    readonly property bool letterShift:
        (shiftLatched || backend.shiftHeld) !== backend.capsLocked

    // ------------------------------------------------------------ IME status
    readonly property string imeStatusText: {
        if (!backend.keyboardAvailable) {
            return "按键注入不可用"
        }
        if (backend.imeState === 2) {
            return "fcitx5 · 中文"
        }
        if (backend.imeState === 1) {
            return "fcitx5 · 英文"
        }
        return "fcitx5 · 待命"
    }
    readonly property color imeStatusColor: {
        if (!backend.keyboardAvailable) {
            return "#e05a5a"
        }
        if (backend.imeState === 2) {
            return root.accent
        }
        if (backend.imeState === 1) {
            return root.isDark ? "#b9c7dd" : "#7a8ca5"
        }
        return "#e0a84f"
    }

    onVisibleChanged: {
        if (!visible) {
            shiftLatched = false
            ctrlLatched = false
            altLatched = false
            metaLatched = false
        }
    }

    // -------------------------------------------------------------- keyboard
    readonly property var keyRows: [
        [
            { label: "`", altLabel: "~", code: 41, w: 1.0 },
            { label: "1", altLabel: "!", code: 2, w: 1.0 },
            { label: "2", altLabel: "@", code: 3, w: 1.0 },
            { label: "3", altLabel: "#", code: 4, w: 1.0 },
            { label: "4", altLabel: "$", code: 5, w: 1.0 },
            { label: "5", altLabel: "%", code: 6, w: 1.0 },
            { label: "6", altLabel: "^", code: 7, w: 1.0 },
            { label: "7", altLabel: "&", code: 8, w: 1.0 },
            { label: "8", altLabel: "*", code: 9, w: 1.0 },
            { label: "9", altLabel: "(", code: 10, w: 1.0 },
            { label: "0", altLabel: ")", code: 11, w: 1.0 },
            { label: "-", altLabel: "_", code: 12, w: 1.0 },
            { label: "=", altLabel: "+", code: 13, w: 1.0 },
            { label: "Backspace", code: 14, w: 2.0, repeatable: true }
        ],
        [
            { label: "Tab", code: 15, w: 1.5 },
            { label: "Q", code: 16, w: 1.0, letter: true },
            { label: "W", code: 17, w: 1.0, letter: true },
            { label: "E", code: 18, w: 1.0, letter: true },
            { label: "R", code: 19, w: 1.0, letter: true },
            { label: "T", code: 20, w: 1.0, letter: true },
            { label: "Y", code: 21, w: 1.0, letter: true },
            { label: "U", code: 22, w: 1.0, letter: true },
            { label: "I", code: 23, w: 1.0, letter: true },
            { label: "O", code: 24, w: 1.0, letter: true },
            { label: "P", code: 25, w: 1.0, letter: true },
            { label: "[", altLabel: "{", code: 26, w: 1.0 },
            { label: "]", altLabel: "}", code: 27, w: 1.0 },
            { label: "\\", altLabel: "|", code: 43, w: 1.5 }
        ],
        [
            { label: "Caps", code: 58, w: 1.75, action: "caps" },
            { label: "A", code: 30, w: 1.0, letter: true },
            { label: "S", code: 31, w: 1.0, letter: true },
            { label: "D", code: 32, w: 1.0, letter: true },
            { label: "F", code: 33, w: 1.0, letter: true },
            { label: "G", code: 34, w: 1.0, letter: true },
            { label: "H", code: 35, w: 1.0, letter: true },
            { label: "J", code: 36, w: 1.0, letter: true },
            { label: "K", code: 37, w: 1.0, letter: true },
            { label: "L", code: 38, w: 1.0, letter: true },
            { label: ";", altLabel: ":", code: 39, w: 1.0 },
            { label: "'", altLabel: "\"", code: 40, w: 1.0 },
            { label: "Enter", code: 28, w: 2.25 }
        ],
        [
            { label: "Shift", code: 42, w: 2.25, action: "shift" },
            { label: "Z", code: 44, w: 1.0, letter: true },
            { label: "X", code: 45, w: 1.0, letter: true },
            { label: "C", code: 46, w: 1.0, letter: true },
            { label: "V", code: 47, w: 1.0, letter: true },
            { label: "B", code: 48, w: 1.0, letter: true },
            { label: "N", code: 49, w: 1.0, letter: true },
            { label: "M", code: 50, w: 1.0, letter: true },
            { label: ",", altLabel: "<", code: 51, w: 1.0 },
            { label: ".", altLabel: ">", code: 52, w: 1.0 },
            { label: "/", altLabel: "?", code: 53, w: 1.0 },
            { label: "Shift", code: 54, w: 2.75, action: "shift" }
        ],
        [
            { label: "Ctrl", code: 29, w: 1.2, action: "ctrl" },
            { label: "Win", code: 125, w: 1.0, action: "meta" },
            { label: "Alt", code: 56, w: 1.2, action: "alt" },
            { label: "中/英", code: 0, w: 1.4, action: "ime" },
            { label: "空格", code: 57, w: 5.0 },
            { label: "Alt", code: 100, w: 1.2, action: "alt" },
            { label: "Ctrl", code: 97, w: 1.2, action: "ctrl" },
            { label: "←", code: 105, w: 0.7 },
            { label: "↑", code: 103, w: 0.7 },
            { label: "↓", code: 108, w: 0.7 },
            { label: "→", code: 106, w: 0.7 }
        ]
    ]

    function activateKey(key) {
        if (!backend.keyboardAvailable) {
            return
        }

        switch (key.action) {
        case "shift":
            shiftLatched = !shiftLatched
            return
        case "ctrl":
            ctrlLatched = !ctrlLatched
            return
        case "alt":
            altLatched = !altLatched
            return
        case "meta":
            metaLatched = !metaLatched
            return
        case "ime":
            backend.toggleIme()
            return
        default:
            break
        }

        let modifiers = 0
        if (ctrlLatched) {
            modifiers |= 2
        }
        if (altLatched) {
            modifiers |= 4
        }
        if (metaLatched) {
            modifiers |= 8
        }
        if (shiftLatched) {
            modifiers |= 1
        }

        backend.tapKey(key.code, modifiers)

        shiftLatched = false
        ctrlLatched = false
        altLatched = false
        metaLatched = false
    }

    function keyIsActive(key) {
        switch (key.action) {
        case "shift":
            return shiftLatched || backend.shiftHeld
        case "caps":
            return backend.capsLocked
        case "numlock":
            return backend.numLocked
        case "scrolllock":
            return backend.scrollLocked
        case "ctrl":
            return ctrlLatched
        case "alt":
            return altLatched
        case "meta":
            return metaLatched
        case "ime":
            return backend.imeActive
        default:
            return false
        }
    }

    readonly property var fullKeyList: buildFullKeys()

    function buildFullKeys() {
        var keys = []

        function add(label, code, x, y, w, h, extra) {
            var item = {
                label: label,
                code: code,
                x: x,
                y: y,
                w: w,
                h: h === undefined ? 1 : h
            }
            if (extra) {
                for (var name in extra) {
                    item[name] = extra[name]
                }
            }
            keys.push(item)
        }

        // Function row, grouping keys like a physical keyboard.
        add("Esc", 1, 0, 0, 1, 1)
        var functionCodes = [59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 87, 88]
        var functionX = [2, 3, 4, 5, 6.5, 7.5, 8.5, 9.5, 11, 12, 13, 14]
        for (var fi = 0; fi < functionCodes.length; ++fi) {
            add("F" + (fi + 1), functionCodes[fi], functionX[fi], 0, 1, 1)
        }
        add("PrtSc", 99, 15.5, 0, 1, 1)
        add("ScrLk", 70, 16.5, 0, 1, 1, { action: "scrolllock" })
        add("Pause", 119, 17.5, 0, 1, 1)

        // Main number row.
        var numberLabels = ["`", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "-", "="]
        var numberAlt = ["~", "!", "@", "#", "$", "%", "^", "&", "*", "(", ")", "_", "+"]
        var numberCodes = [41, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13]
        for (var ni = 0; ni < numberCodes.length; ++ni) {
            add(numberLabels[ni], numberCodes[ni], ni, 1, 1, 1,
                { altLabel: numberAlt[ni] })
        }
        add("Backspace", 14, 13, 1, 2, 1, { repeatable: true })

        // QWERTY row.
        add("Tab", 15, 0, 2, 1.5, 1)
        var qwertyLabels = ["Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P"]
        var qwertyCodes = [16, 17, 18, 19, 20, 21, 22, 23, 24, 25]
        for (var qi = 0; qi < qwertyCodes.length; ++qi) {
            add(qwertyLabels[qi], qwertyCodes[qi], 1.5 + qi, 2, 1, 1,
                { letter: true })
        }
        add("[", 26, 11.5, 2, 1, 1, { altLabel: "{" })
        add("]", 27, 12.5, 2, 1, 1, { altLabel: "}" })
        add("\\", 43, 13.5, 2, 1.5, 1, { altLabel: "|" })

        // Home row.
        add("Caps", 58, 0, 3, 1.75, 1, { action: "caps" })
        var asdfLabels = ["A", "S", "D", "F", "G", "H", "J", "K", "L"]
        var asdfCodes = [30, 31, 32, 33, 34, 35, 36, 37, 38]
        for (var ai = 0; ai < asdfCodes.length; ++ai) {
            add(asdfLabels[ai], asdfCodes[ai], 1.75 + ai, 3, 1, 1,
                { letter: true })
        }
        add(";", 39, 10.75, 3, 1, 1, { altLabel: ":" })
        add("'", 40, 11.75, 3, 1, 1, { altLabel: "\"" })
        add("Enter", 28, 12.75, 3, 2.25, 1)

        // Bottom letter row.
        add("Shift", 42, 0, 4, 2.25, 1, { action: "shift" })
        var zxcvLabels = ["Z", "X", "C", "V", "B", "N", "M"]
        var zxcvCodes = [44, 45, 46, 47, 48, 49, 50]
        for (var zi = 0; zi < zxcvCodes.length; ++zi) {
            add(zxcvLabels[zi], zxcvCodes[zi], 2.25 + zi, 4, 1, 1,
                { letter: true })
        }
        add(",", 51, 9.25, 4, 1, 1, { altLabel: "<" })
        add(".", 52, 10.25, 4, 1, 1, { altLabel: ">" })
        add("/", 53, 11.25, 4, 1, 1, { altLabel: "?" })
        add("Shift", 54, 12.25, 4, 2.75, 1, { action: "shift" })

        // Main bottom row.  The IME key stays in the main block so Chinese
        // input remains reachable without adding a separate toolbar control.
        add("Ctrl", 29, 0, 5, 1.25, 1, { action: "ctrl" })
        add("Win", 125, 1.25, 5, 1.25, 1, { action: "meta" })
        add("Alt", 56, 2.5, 5, 1.25, 1, { action: "alt" })
        add("中/英", 0, 3.75, 5, 1.25, 1, { action: "ime" })
        add("空格", 57, 5, 5, 5, 1)
        add("Alt", 100, 10, 5, 1.25, 1, { action: "alt" })
        add("Win", 126, 11.25, 5, 1.25, 1, { action: "meta" })
        add("Menu", 127, 12.5, 5, 1.25, 1)
        add("Ctrl", 97, 13.75, 5, 1.25, 1, { action: "ctrl" })

        // Navigation cluster.
        add("Ins", 110, 15.5, 1, 1, 1)
        add("Home", 102, 16.5, 1, 1, 1)
        add("PgUp", 104, 17.5, 1, 1, 1)
        add("Del", 111, 15.5, 2, 1, 1)
        add("End", 107, 16.5, 2, 1, 1)
        add("PgDn", 109, 17.5, 2, 1, 1)
        add("↑", 103, 16.5, 4, 1, 1)
        add("←", 105, 15.5, 5, 1, 1)
        add("↓", 108, 16.5, 5, 1, 1)
        add("→", 106, 17.5, 5, 1, 1)

        // Numeric keypad.  The plus and Enter keys span two rows like a real
        // numpad.
        add("Num", 69, 19, 1, 1, 1, { action: "numlock" })
        add("/", 98, 20, 1, 1, 1)
        add("*", 55, 21, 1, 1, 1)
        add("-", 74, 22, 1, 1, 1)
        add("7", 71, 19, 2, 1, 1)
        add("8", 72, 20, 2, 1, 1)
        add("9", 73, 21, 2, 1, 1)
        add("+", 78, 22, 2, 1, 2)
        add("4", 75, 19, 3, 1, 1)
        add("5", 76, 20, 3, 1, 1)
        add("6", 77, 21, 3, 1, 1)
        add("1", 79, 19, 4, 1, 1)
        add("2", 80, 20, 4, 1, 1)
        add("3", 81, 21, 4, 1, 1)
        add("Enter", 96, 22, 4, 1, 2)
        add("0", 82, 19, 5, 2, 1)
        add(".", 83, 21, 5, 1, 1)

        return keys
    }

    // ------------------------------------------------------------ background
    Rectangle {
        anchors.fill: parent
        radius: root.panelRadius
        gradient: Gradient {
            GradientStop {
                position: 0.0
                color: root.isDark ? Qt.rgba(0.10, 0.14, 0.24, 0.50 * root.glassFillScale)
                                   : Qt.rgba(0.88, 0.94, 1.0, 0.34 * root.glassFillScale)
            }
            GradientStop {
                position: 0.48
                color: root.isDark ? Qt.rgba(0.05, 0.075, 0.13, 0.38 * root.glassFillScale)
                                   : Qt.rgba(0.82, 0.90, 0.99, 0.18 * root.glassFillScale)
            }
            GradientStop {
                position: 1.0
                color: root.isDark ? Qt.rgba(0.04, 0.06, 0.11, 0.44 * root.glassFillScale)
                                   : Qt.rgba(0.80, 0.90, 1.0, 0.22 * root.glassFillScale)
            }
        }
        border.width: 1.2
        border.color: root.isDark ? Qt.rgba(1, 1, 1, 0.32) : Qt.rgba(1, 1, 1, 0.84)
    }

    // Slow ambient colour fields.  Their edges are fully transparent, so they
    // can safely live inside the rounded panel without a mask.
    Image {
        id: blueBlob
        source: "qrc:/assets/glow-blue.png"
        width: 600
        height: 600
        x: root.width * 0.70 - width / 2
        y: root.height * 0.16 - height / 2
        opacity: (root.isDark ? 0.36 : 0.26) * root.glassFillScale
        smooth: true

        transform: Translate {
            x: 0
            y: 0
            SequentialAnimation on x {
                loops: Animation.Infinite
                running: root.ambientMotion && root.visible
                NumberAnimation {
                    from: -12; to: 14; duration: 17000
                    easing.type: Easing.InOutSine
                }
                NumberAnimation {
                    from: 14; to: -12; duration: 17000
                    easing.type: Easing.InOutSine
                }
            }
            SequentialAnimation on y {
                loops: Animation.Infinite
                running: root.ambientMotion && root.visible
                NumberAnimation {
                    from: -8; to: 10; duration: 14000
                    easing.type: Easing.InOutSine
                }
                NumberAnimation {
                    from: 10; to: -8; duration: 14000
                    easing.type: Easing.InOutSine
                }
            }
        }
    }

    Image {
        id: violetBlob
        source: "qrc:/assets/glow-violet.png"
        width: 560
        height: 560
        x: root.width * 0.26 - width / 2
        y: root.height * 0.83 - height / 2
        opacity: (root.isDark ? 0.36 : 0.24) * root.glassFillScale
        smooth: true

        transform: Translate {
            x: 0
            y: 0
            SequentialAnimation on x {
                loops: Animation.Infinite
                running: root.ambientMotion && root.visible
                NumberAnimation {
                    from: -10; to: 12; duration: 21000
                    easing.type: Easing.InOutSine
                }
                NumberAnimation {
                    from: 12; to: -10; duration: 21000
                    easing.type: Easing.InOutSine
                }
            }
            SequentialAnimation on y {
                loops: Animation.Infinite
                running: root.ambientMotion && root.visible
                NumberAnimation {
                    from: 6; to: -10; duration: 18000
                    easing.type: Easing.InOutSine
                }
                NumberAnimation {
                    from: -10; to: 6; duration: 18000
                    easing.type: Easing.InOutSine
                }
            }
        }
    }

    Image {
        id: mintBlob
        source: "qrc:/assets/glow-mint.png"
        width: 480
        height: 480
        x: root.width * 0.63 - width / 2
        y: root.height * 0.93 - height / 2
        opacity: (root.isDark ? 0.22 : 0.16) * root.glassFillScale
        smooth: true

        transform: Translate {
            x: 0
            y: 0
            SequentialAnimation on x {
                loops: Animation.Infinite
                running: root.ambientMotion && root.visible
                NumberAnimation {
                    from: -8; to: 10; duration: 23000
                    easing.type: Easing.InOutSine
                }
                NumberAnimation {
                    from: 10; to: -8; duration: 23000
                    easing.type: Easing.InOutSine
                }
            }
            SequentialAnimation on y {
                loops: Animation.Infinite
                running: root.ambientMotion && root.visible
                NumberAnimation {
                    from: -6; to: 8; duration: 19000
                    easing.type: Easing.InOutSine
                }
                NumberAnimation {
                    from: 8; to: -6; duration: 19000
                    easing.type: Easing.InOutSine
                }
            }
        }
    }

    // Thin dispersion glow along the upper rim.
    Rectangle {
        x: 2
        y: 2
        width: parent.width - 4
        height: root.height * 0.44
        topLeftRadius: root.panelRadius - 2
        topRightRadius: root.panelRadius - 2
        gradient: Gradient {
            GradientStop {
                position: 0.0
                color: root.isDark ? Qt.rgba(1, 1, 1, 0.08) : Qt.rgba(1, 1, 1, 0.12)
            }
            GradientStop {
                position: 0.5
                color: root.isDark ? Qt.rgba(1, 1, 1, 0.015) : Qt.rgba(1, 1, 1, 0.02)
            }
            GradientStop {
                position: 1.0
                color: Qt.rgba(1, 1, 1, 0.0)
            }
        }
    }

    // --------------------------------------------------------------- content
    Item {
        id: content
        anchors.fill: parent
        anchors.leftMargin: root.sidePad
        anchors.rightMargin: root.sidePad
        anchors.topMargin: root.topPad

        Column {
            id: mainColumn
            width: parent.width
            spacing: 0

            Item {
                id: header
                width: parent.width
                height: root.headerHeight

                // The header is the drag handle.  Buttons are later siblings
                // and therefore still receive their own presses; everything
                // else in the strip starts a drag.
                MouseArea {
                    id: headerDragArea
                    anchors.fill: parent
                    acceptedButtons: Qt.LeftButton
                    hoverEnabled: true
                    preventStealing: true
                    cursorShape: pressed ? Qt.ClosedHandCursor : Qt.SizeAllCursor

                    onPressed: backend.beginDrag()
                    onReleased: backend.endDrag()
                    onCanceled: backend.endDrag()
                    onDoubleClicked: backend.redockWindow()
                }

                Row {
                    id: leftCluster
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 6

                    Item {
                        width: 6
                        height: 10
                        anchors.verticalCenter: parent.verticalCenter

                        Repeater {
                            model: [0, 1, 2, 3, 4, 5]

                            Rectangle {
                                required property int modelData
                                width: 2
                                height: 2
                                radius: 1
                                color: root.textColor
                                opacity: 0.38
                                x: (modelData % 2) * 4
                                y: Math.floor(modelData / 2) * 4
                            }
                        }
                    }

                    Image {
                        source: "qrc:/assets/neko-osk.svg"
                        sourceSize.width: 64
                        sourceSize.height: 64
                        width: 22
                        height: 22
                        anchors.verticalCenter: parent.verticalCenter
                        smooth: true
                        fillMode: Image.PreserveAspectFit
                    }

                    Text {
                        objectName: "oskAdaptiveText"
                        property int contrastMode: -1
                        text: "Neko 软键盘"
                        color: contrastMode === 1 ? root.adaptiveLightTextColor
                               : contrastMode === 0 ? root.adaptiveDarkTextColor
                               : root.textColor
                        style: Text.Outline
                        styleColor: contrastMode === 1 ? root.adaptiveLightTextOutlineColor
                                    : contrastMode === 0 ? root.adaptiveDarkTextOutlineColor
                                    : (root.isDark ? Qt.rgba(0, 0, 0, 0.88)
                                                   : Qt.rgba(1, 1, 1, 0.92))
                        anchors.verticalCenter: parent.verticalCenter
                        font.family: "Noto Sans CJK SC"
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                    }

                    Rectangle {
                        id: statusPill
                        width: statusRow.implicitWidth + 16
                        height: 21
                        radius: 10.5
                        anchors.verticalCenter: parent.verticalCenter
                        color: root.isDark ? Qt.rgba(1, 1, 1, 0.11 * root.glassFillScale)
                                           : Qt.rgba(1, 1, 1, 0.27 * root.glassFillScale)
                        border.width: 1
                        border.color: root.isDark ? Qt.rgba(1, 1, 1, 0.22)
                                                  : Qt.rgba(1, 1, 1, 0.58)

                        Row {
                            id: statusRow
                            anchors.centerIn: parent
                            spacing: 5

                            Rectangle {
                                width: 5
                                height: 5
                                radius: 2.5
                                color: root.imeStatusColor
                                anchors.verticalCenter: parent.verticalCenter
                            }

                            Text {
                                objectName: "oskAdaptiveText"
                                property int contrastMode: -1
                                text: root.imeStatusText
                                color: contrastMode === 1 ? root.adaptiveLightTextColor
                                       : contrastMode === 0 ? root.adaptiveDarkTextColor
                                       : root.textColor
                                style: Text.Outline
                                styleColor: contrastMode === 1 ? root.adaptiveLightTextOutlineColor
                                            : contrastMode === 0 ? root.adaptiveDarkTextOutlineColor
                                            : (root.isDark ? Qt.rgba(0, 0, 0, 0.88)
                                                           : Qt.rgba(1, 1, 1, 0.92))
                                opacity: 0.95
                                font.family: "Noto Sans CJK SC"
                                font.pixelSize: 11
                                font.weight: Font.Medium
                                anchors.verticalCenter: parent.verticalCenter
                            }
                        }
                    }
                }

                Row {
                    id: headerButtons
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 6

                    HeaderButton {
                        objectName: "oskAdaptiveButton"
                        width: 22
                        height: 22
                        label: "◐"
                        fontSize: 14
                        isDark: root.isDark
                        fillScale: root.glassFillScale
                        accentColor: root.accent
                        textColor: root.textColor
                        tooltip: "切换浅色 / 深色玻璃"
                        onClicked: backend.toggleTheme()
                    }

                    HeaderButton {
                        objectName: "oskAdaptiveButton"
                        width: 22
                        height: 22
                        label: root.halfSize ? "1×" : "½"
                        fontSize: root.halfSize ? 11 : 14
                        active: root.halfSize
                        isDark: root.isDark
                        fillScale: root.glassFillScale
                        accentColor: root.accent
                        textColor: root.textColor
                        tooltip: root.halfSize
                                 ? "还原默认大小"
                                 : "缩小到 1/2 大小"
                        onClicked: backend.toggleHalfSize()
                    }

                    HeaderButton {
                        objectName: "oskAdaptiveButton"
                        width: 30
                        height: 22
                        label: "全键"
                        fontSize: 10
                        active: root.fullKeys
                        isDark: root.isDark
                        fillScale: root.glassFillScale
                        accentColor: root.accent
                        textColor: root.textColor
                        tooltip: root.fullKeys
                                 ? "返回紧凑键盘"
                                 : "显示完整键盘（F1–F12、导航区、Win/Menu、数字小键盘）"
                        onClicked: backend.toggleFullKeys()
                    }

                    HeaderButton {
                        objectName: "oskAdaptiveButton"
                        visible: backend.trayAvailable
                        width: 22
                        height: 22
                        label: "–"
                        fontSize: 14
                        labelOffsetY: -1
                        isDark: root.isDark
                        fillScale: root.glassFillScale
                        accentColor: root.accent
                        textColor: root.textColor
                        tooltip: "隐藏到系统托盘"
                        onClicked: backend.hideToTray()
                    }

                }
            }

            Item {
                width: parent.width
                height: root.headerGap
            }

            Item {
                id: keyArea
                width: parent.width
                height: root.keysAreaHeight

                Column {
                    id: rowsColumn
                    visible: !root.fullKeys
                    width: parent.width
                    spacing: root.rowGap

                    Repeater {
                        model: root.keyRows

                        delegate: Row {
                            id: keyRow
                            required property var modelData
                            property var rowKeys: modelData

                            width: root.contentWidth
                            height: root.rowHeight
                            spacing: root.keyGap

                            Repeater {
                                model: keyRow.rowKeys

                                delegate: GlassKey {
                                    id: glassKey
                                    required property var modelData
                                    objectName: "oskKey"

                                    width: modelData.w * root.unitWidth
                                           + (modelData.w - 1) * root.keyGap
                                    height: root.rowHeight
                                    label: modelData.label
                                    altLabel: modelData.altLabel !== undefined
                                              ? modelData.altLabel : ""
                                    isLetter: modelData.letter === true
                                    uppercase: root.letterShift
                                    active: root.keyIsActive(modelData)
                                    repeatable: modelData.repeatable === true
                                    isDark: root.isDark
                                    fillScale: root.glassFillScale
                                    accentColor: root.accent
                                    textColor: root.keyTextColor
                                    activeTextColor: root.keyActiveTextColor
                                    mainFontSize: root.keyMainFontSize
                                    altFontSize: root.keyAltFontSize
                                    onActivated: root.activateKey(modelData)
                                }
                            }
                        }
                    }
                }

                Item {
                    id: fullKeysArea
                    visible: root.fullKeys
                    anchors.fill: parent

                    Repeater {
                        model: root.fullKeyList

                        delegate: GlassKey {
                            id: fullGlassKey
                            required property var modelData
                            objectName: "oskKey"

                            x: modelData.x * (root.unitWidth + root.keyGap)
                            y: modelData.y * (root.rowHeight + root.rowGap)
                            width: modelData.w * root.unitWidth
                                   + (modelData.w - 1) * root.keyGap
                            height: modelData.h * root.rowHeight
                                    + (modelData.h - 1) * root.rowGap
                            label: modelData.label
                            altLabel: modelData.altLabel !== undefined
                                      ? modelData.altLabel : ""
                            isLetter: modelData.letter === true
                            uppercase: root.letterShift
                            active: root.keyIsActive(modelData)
                            repeatable: modelData.repeatable === true
                            isDark: root.isDark
                            fillScale: root.glassFillScale
                            accentColor: root.accent
                            textColor: root.keyTextColor
                            activeTextColor: root.keyActiveTextColor
                            mainFontSize: root.keyMainFontSize
                            altFontSize: root.keyAltFontSize
                            onActivated: root.activateKey(modelData)
                        }
                    }
                }
            }
        }
    }

    // crisp rim highlight over the whole panel
    Rectangle {
        anchors.fill: parent
        radius: root.panelRadius
        color: "transparent"
        border.width: 1.2
        border.color: root.isDark ? Qt.rgba(1, 1, 1, 0.34) : Qt.rgba(1, 1, 1, 0.86)
        z: 100
    }

    Rectangle {
        anchors.fill: parent
        anchors.margins: 2
        radius: root.panelRadius - 2
        color: "transparent"
        border.width: 1
        border.color: root.isDark ? Qt.rgba(1, 1, 1, 0.07) : Qt.rgba(1, 1, 1, 0.18)
        z: 101
    }
}
