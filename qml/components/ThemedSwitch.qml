import QtQuick
import QtQuick.Controls
import KamLynk

// Themed pill toggle switch.
Switch {
    id: control
    hoverEnabled: true
    opacity: enabled ? 1.0 : 0.45

    indicator: Rectangle {
        implicitWidth: 46
        implicitHeight: 26
        x: control.leftPadding
        y: parent.height / 2 - height / 2
        radius: height / 2
        color: control.checked ? (Theme.isGlass ? Theme.ok : Theme.accent) : "#39393D"
        border.color: control.checked ? "#40FFFFFF" : Theme.border
        border.width: 1
        Behavior on color { ColorAnimation { duration: Theme.motionQuick } }

        Rectangle {
            x: control.checked ? parent.width - width - 2 : 2
            y: 2
            width: control.down ? 24 : 22
            height: 22
            radius: 11
            color: "#FFFFFF"
            Behavior on x { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
            Behavior on width { NumberAnimation { duration: Theme.motionQuick } }
        }
    }

    contentItem: Label {
        text: control.text
        font.pixelSize: 14
        color: Theme.text
        verticalAlignment: Text.AlignVCenter
        leftPadding: control.indicator.width + control.spacing
    }
}
