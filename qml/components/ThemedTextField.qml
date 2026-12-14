import QtQuick
import QtQuick.Controls
import KamLynk

// Themed rounded text input with crisp focus ring.
TextField {
    id: field
    implicitHeight: 38
    topInset: 0
    bottomInset: 0
    topPadding: 0
    bottomPadding: 0
    leftPadding: 12
    rightPadding: 12
    verticalAlignment: TextInput.AlignVCenter
    color: Theme.text
    placeholderTextColor: Theme.textDim
    selectionColor: Theme.accent
    selectedTextColor: "#FFFFFF"
    font.pixelSize: 14

    background: Rectangle {
        implicitHeight: 38
        radius: Theme.radiusControl
        color: Theme.panel
        border.color: field.activeFocus ? Theme.accent : (field.hovered ? Theme.borderStrong : Theme.border)
        border.width: field.activeFocus ? 1.5 : 1
        Behavior on border.color { ColorAnimation { duration: Theme.motionQuick } }
    }
}
