import QtQuick
import QtQuick.Controls
import KamLynk

// Themed tactile button: primary (accent), secondary (panel/glass), or destructive (red).
Button {
    id: control
    property string variant: highlighted ? "primary" : "secondary" // "primary" | "secondary" | "destructive"

    implicitHeight: 38
    topInset: 0
    bottomInset: 0
    topPadding: 0
    bottomPadding: 0
    leftPadding: 18
    rightPadding: 18
    hoverEnabled: true
    opacity: enabled ? 1.0 : 0.42
    scale: control.down ? 0.96 : 1.0
    Behavior on scale { NumberAnimation { duration: Theme.motionQuick; easing.type: Easing.OutCubic } }

    readonly property color baseColor: variant === "primary" ? Theme.accent
                                     : variant === "destructive" ? Theme.record
                                     : Theme.panelRaised

    background: Item {
        implicitHeight: 38
        GlassSurface {
            anchors.fill: parent
            backdropItem: null
            visible: Theme.isGlass && control.variant === "secondary"
            radius: Theme.radiusControl
            blurRadius: 10.0
            refraction: 6.0
            tintColor: control.down ? "#D82A2E38"
                     : control.hovered ? "#CC242830" : "#B01B1E24"
        }
        Rectangle {
            anchors.fill: parent
            visible: !Theme.isGlass || control.variant !== "secondary"
            radius: Theme.radiusControl
            color: control.down ? Qt.darker(control.baseColor, 1.15)
                 : control.hovered ? Qt.lighter(control.baseColor, 1.12) : control.baseColor
            border.color: (!Theme.isGlass && control.variant === "secondary") ? Theme.border : "transparent"
            border.width: (!Theme.isGlass && control.variant === "secondary") ? 1 : 0
            Behavior on color { ColorAnimation { duration: Theme.motionQuick } }
        }
    }

    contentItem: Label {
        text: control.text
        font.pixelSize: 14
        font.weight: Font.DemiBold
        color: variant === "secondary" ? Theme.text : "#FFFFFF"
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
