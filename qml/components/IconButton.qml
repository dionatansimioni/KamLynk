import QtQuick
import QtQuick.Controls
import KamLynk

// Capsule/squircle icon button with tactile press scale & subtle active rim.
AbstractButton {
    id: control
    property color color: Theme.panelRaised
    property color textColor: Theme.text
    property int size: 38
    property string tip: ""
    property url iconSource
    property int iconSize: 18

    readonly property bool hasIcon: iconSource.toString().length > 0

    implicitWidth: hasIcon && text.length === 0 ? size : Math.max(size, contentItem.implicitWidth + 22)
    implicitHeight: size
    hoverEnabled: true
    opacity: enabled ? 1.0 : 0.38
    scale: control.down ? 0.95 : 1.0
    Behavior on scale { NumberAnimation { duration: Theme.motionQuick; easing.type: Easing.OutCubic } }

    ToolTip.visible: tip.length > 0 && hovered
    ToolTip.text: tip
    ToolTip.delay: 600

    background: GlassSurface {
        backdropItem: null
        radius: control.height / 2
        blurRadius: 10.0
        refraction: 6.0
        tintColor: control.checked ? "#480A84FF"
                 : control.down ? "#D82A2E38"
                 : control.hovered ? "#CC242830" : "#B01B1E24"
    }
    contentItem: Item {
        implicitWidth: row.implicitWidth
        implicitHeight: row.implicitHeight
        Row {
            id: row
            anchors.centerIn: parent
            spacing: 6
            Image {
                visible: control.hasIcon
                anchors.verticalCenter: parent.verticalCenter
                source: control.iconSource
                sourceSize: Qt.size(control.iconSize, control.iconSize)
                width: control.iconSize
                height: control.iconSize
            }
            Label {
                visible: control.text.length > 0
                anchors.verticalCenter: parent.verticalCenter
                text: control.text
                color: control.checked ? Theme.accent : control.textColor
                font.pixelSize: 14
                font.weight: Font.Medium
            }
        }
    }
}
