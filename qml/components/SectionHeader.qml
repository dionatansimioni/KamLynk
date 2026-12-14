import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import KamLynk

ColumnLayout {
    id: header
    property string text: ""
    Layout.fillWidth: true
    Layout.topMargin: 16
    spacing: 6

    Rectangle {
        Layout.fillWidth: true
        height: 1
        color: Theme.border
    }
    Label {
        Layout.fillWidth: true
        text: header.text
        font.pixelSize: 11
        font.weight: Font.DemiBold
        font.letterSpacing: 1.1
        color: Theme.textDim
    }
}
