import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import KamLynk

// Themed ComboBox: rounded control, custom chevron, frosted/flat popup & rounded items.
ComboBox {
    id: combo
    implicitHeight: 38
    topInset: 0
    bottomInset: 0
    leftPadding: 12
    rightPadding: 28
    hoverEnabled: true
    opacity: enabled ? 1.0 : 0.45

    scale: combo.down ? 0.985 : 1.0
    Behavior on scale { NumberAnimation { duration: Theme.motionQuick; easing.type: Easing.OutCubic } }

    background: Rectangle {
        radius: Theme.radiusControl
        color: combo.down ? Qt.lighter(Theme.panelRaised, 1.24)
             : combo.hovered ? Qt.lighter(Theme.panelRaised, 1.12) : Theme.panelRaised
        border.color: combo.activeFocus || combo.popup.visible ? Theme.accent : Theme.border
        border.width: 1
        Behavior on color { ColorAnimation { duration: Theme.motionQuick } }
    }

    contentItem: Label {
        text: combo.displayText
        font.pixelSize: 13
        font.weight: Font.Medium
        color: Theme.text
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    indicator: Label {
        anchors.right: parent.right
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        text: "⌄"
        font.pixelSize: 14
        font.weight: Font.Bold
        color: Theme.textDim
    }

    delegate: ItemDelegate {
        id: itemDel
        required property var modelData
        required property int index
        width: combo.popup.width - 12
        height: 34
        highlighted: combo.highlightedIndex === index
        hoverEnabled: true

        contentItem: RowLayout {
            spacing: 8
            Label {
                Layout.fillWidth: true
                text: combo.textRole ? (Array.isArray(combo.model) ? modelData[combo.textRole] : modelData) : modelData
                font.pixelSize: 13
                font.weight: combo.currentIndex === itemDel.index ? Font.DemiBold : Font.Normal
                color: combo.currentIndex === itemDel.index ? "#FFFFFF" : Theme.text
                elide: Text.ElideRight
                verticalAlignment: Text.AlignVCenter
            }
            Label {
                visible: combo.currentIndex === itemDel.index
                text: "✓"
                font.pixelSize: 12
                font.weight: Font.Bold
                color: Theme.accent
            }
        }

        background: Rectangle {
            radius: Theme.radiusCompact
            color: itemDel.highlighted || itemDel.hovered ? Theme.accentSoft : "transparent"
            Behavior on color { ColorAnimation { duration: 80 } }
        }
    }

    popup: Popup {
        y: combo.height + 4
        width: Math.max(combo.width, 180)
        implicitHeight: Math.min(contentItem.implicitHeight + 12, 340)
        padding: 6

        enter: Transition {
            ParallelAnimation {
                NumberAnimation { property: "opacity"; from: 0.0; to: 1.0; duration: Theme.motionQuick; easing.type: Easing.OutCubic }
                NumberAnimation { property: "scale"; from: 0.96; to: 1.0; duration: Theme.motionQuick; easing.type: Easing.OutCubic }
            }
        }

        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: combo.popup.visible ? combo.delegateModel : null
            currentIndex: combo.highlightedIndex
            spacing: 2
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
        }

        background: GlassSurface {
            radius: Theme.radius
            blurRadius: 16.0
            refraction: 9.0
            tintColor: "#DC14161C"
        }
    }
}
