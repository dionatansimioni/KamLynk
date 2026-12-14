import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import KamLynk.Backend
import KamLynk

// Inspector-style stacked picker with themed surface & hairline rim.
ColumnLayout {
    id: picker
    required property CameraProperty prop
    property string label: prop ? prop.name : ""

    visible: prop && prop.available
    Layout.fillWidth: true
    spacing: 5

    Label {
        Layout.fillWidth: true
        text: picker.label
        color: Theme.textDim
        font.pixelSize: 11
        font.weight: Font.Medium
        font.letterSpacing: 0.3
        elide: Text.ElideRight
    }
    HoverHandler { id: hover }
    ToolTip.visible: hover.hovered && picker.prop && picker.prop.description.length > 0
    ToolTip.text: picker.prop ? picker.prop.description : ""
    ToolTip.delay: 700

    ThemedComboBox {
        id: combo
        Layout.fillWidth: true
        enabled: picker.prop && picker.prop.writable
        model: picker.prop ? picker.prop.options : []
        currentIndex: picker.prop ? picker.prop.index : -1
        displayText: picker.prop ? picker.prop.text : "--"
        onActivated: index => picker.prop.setIndex(index)
    }
}
