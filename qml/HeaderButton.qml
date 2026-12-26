import QtQuick
import QtQuick.Controls

Item {
    id: root

    property string label: ""
    property string tooltip: ""
    property bool active: false
    property bool isDark: false
    property real fillScale: 1.0
    property int contrastMode: -1
    property color accentColor: "#3478f6"
    property color textColor: "#13243a"
    property color activeTextColor: "#ffffff"
    property real fontSize: 13
    property real labelOffsetY: 0

    signal clicked()

    readonly property bool hovered: area.containsMouse
    readonly property bool pressed: area.pressed
    readonly property real radiusValue: height / 2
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

    implicitWidth: 58
    implicitHeight: 26
    opacity: enabled ? 1 : 0.4
    scale: pressed ? 0.94 : 1

    Behavior on scale {
        NumberAnimation { duration: 80; easing.type: Easing.OutCubic }
    }

    Rectangle {
        anchors.fill: parent
        radius: root.radiusValue
        gradient: Gradient {
            GradientStop {
                position: 0.0
                color: root.active
                       ? Qt.lighter(root.accentColor, 1.14)
                       : (root.isDark ? Qt.rgba(1, 1, 1, 0.15 * root.fillScale)
                                      : Qt.rgba(1, 1, 1, 0.30 * root.fillScale))
            }
            GradientStop {
                position: 1.0
                color: root.active
                       ? root.accentColor
                       : (root.isDark ? Qt.rgba(1, 1, 1, 0.065 * root.fillScale)
                                      : Qt.rgba(1, 1, 1, 0.13 * root.fillScale))
            }
        }
        border.width: 1
        border.color: root.active
                      ? Qt.rgba(1, 1, 1, 0.62)
                      : (root.isDark ? Qt.rgba(1, 1, 1, 0.22) : Qt.rgba(1, 1, 1, 0.58))
    }

    Rectangle {
        anchors.fill: parent
        radius: root.radiusValue
        color: "white"
        opacity: root.hovered ? 0.10 : 0.0
        Behavior on opacity { NumberAnimation { duration: 100 } }
    }

    Rectangle {
        x: 2
        y: 1.5
        width: parent.width - 4
        height: 1
        radius: 0.5
        color: "white"
        opacity: root.active ? 0.35 : 0.5
    }

    Text {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: root.labelOffsetY
        text: root.label
        color: root.resolvedTextColor
        style: Text.Outline
        styleColor: root.resolvedOutlineColor
        font.family: "Noto Sans CJK SC"
        font.pixelSize: root.fontSize
        font.weight: Font.DemiBold
        horizontalAlignment: Text.AlignHCenter
    }

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton
        preventStealing: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }

    ToolTip.visible: area.containsMouse && root.tooltip.length > 0
    ToolTip.text: root.tooltip
    ToolTip.delay: 550
    ToolTip.timeout: 5000
}
