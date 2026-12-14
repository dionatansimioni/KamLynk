import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import KamLynk.Backend
import KamLynk

// One stepped setting (aperture, ISO, mic level…) as a tile: caption, large centered value
// (click for the full list, wheel to step) and a two-segment stepper. Exposure tiles sit in
// a 2-column grid; elsewhere a tile spans the panel. Hover shows what the setting does.
Rectangle {
    id: tile
    required property CameraProperty prop
    property string caption: prop ? prop.name : ""

    visible: prop && prop.available
    Layout.fillWidth: true
    Layout.preferredWidth: 1 // equal columns in the grid
    implicitHeight: 106
    radius: Theme.radius
    color: "transparent"
    opacity: prop && prop.writable ? 1.0 : 0.44
    Behavior on opacity { NumberAnimation { duration: Theme.motionQuick } }

    GlassSurface {
        anchors.fill: parent
        backdropItem: null
        radius: Theme.radius
        blurRadius: 10.0
        refraction: 6.0
        tintColor: hover.hovered ? "#CC22262E" : "#B81A1D24"
    }

    HoverHandler { id: hover }
    ToolTip.visible: hover.hovered && tile.prop && tile.prop.description.length > 0
    ToolTip.text: tile.prop ? tile.prop.description : ""
    ToolTip.delay: 700
    WheelHandler {
        enabled: tile.prop && tile.prop.writable
        onWheel: event => tile.prop.stepBy(event.angleDelta.y > 0 ? 1 : -1)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 2

        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: tile.caption.toUpperCase()
            elide: Text.ElideRight
            color: Theme.textDim
            font.pixelSize: 10
            font.weight: Font.DemiBold
            font.letterSpacing: 1
        }
        Label {
            id: valueLabel
            objectName: "tileValue"
            Layout.fillWidth: true
            Layout.fillHeight: true
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: tile.prop ? tile.prop.text : "--"
            elide: Text.ElideRight
            color: Theme.text
            font.pixelSize: 21
            font.weight: Font.DemiBold
            font.features: { "tnum": 1 }
            MouseArea {
                anchors.fill: parent
                enabled: tile.prop && tile.prop.writable && tile.prop.options.length > 0
                cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                onClicked: valuePopup.opened ? valuePopup.close() : valuePopup.open()
            }
        }
        // Segmented stepper: concentric inner capsule.
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 28
            radius: Theme.radiusCompact
            color: Theme.panel
            border.color: Theme.border
            RowLayout {
                anchors.fill: parent
                spacing: 0
                Repeater {
                    model: [ { glyph: "‹", step: -1 }, { glyph: "›", step: 1 } ]
                    AbstractButton {
                        id: stepButton
                        required property var modelData
                        required property int index
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        enabled: tile.prop && (modelData.step < 0 ? tile.prop.canDecrease : tile.prop.canIncrease)
                        hoverEnabled: true
                        onClicked: tile.prop.stepBy(modelData.step)
                        scale: stepButton.down ? 0.92 : 1.0
                        Behavior on scale { NumberAnimation { duration: Theme.motionQuick; easing.type: Easing.OutCubic } }
                        background: Rectangle {
                            radius: Theme.radiusCompact
                            color: stepButton.down ? Theme.borderStrong
                                 : stepButton.hovered ? Theme.panelRaised : "transparent"
                            Behavior on color { ColorAnimation { duration: Theme.motionQuick } }
                        }
                        contentItem: Label {
                            text: stepButton.modelData.glyph
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            font.pixelSize: 18
                            color: stepButton.enabled ? Theme.text : Theme.textDim
                            opacity: stepButton.enabled ? 1 : 0.4
                        }
                    }
                }
            }
            Rectangle { // divider
                anchors.centerIn: parent
                width: 1
                height: parent.height - 10
                color: Theme.border
            }
        }
    }

    Popup {
        id: valuePopup
        objectName: "tileValuePopup"
        x: (tile.width - width) / 2
        y: tile.height + 6
        width: Math.max(tile.width, 180)
        implicitHeight: Math.min(optionsList.contentHeight + 12, 340)
        padding: 6
        modal: true
        dim: false
        focus: true
        margins: 12
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        enter: Transition {
            ParallelAnimation {
                NumberAnimation { property: "opacity"; from: 0.0; to: 1.0; duration: Theme.motionQuick; easing.type: Easing.OutCubic }
                NumberAnimation { property: "scale"; from: 0.96; to: 1.0; duration: Theme.motionQuick; easing.type: Easing.OutCubic }
            }
        }

        background: GlassSurface {
            radius: Theme.radius
            blurRadius: 16.0
            refraction: 9.0
            tintColor: "#DC14161C"
        }

        contentItem: ListView {
            id: optionsList
            clip: true
            implicitHeight: contentHeight
            spacing: 2
            model: valuePopup.visible && tile.prop ? tile.prop.options : []
            currentIndex: tile.prop ? tile.prop.index : -1
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            delegate: ItemDelegate {
                id: optItem
                required property string modelData
                required property int index
                width: optionsList.width
                height: 34
                hoverEnabled: true
                onClicked: {
                    tile.prop.setIndex(index)
                    valuePopup.close()
                }
                contentItem: RowLayout {
                    spacing: 8
                    Label {
                        Layout.fillWidth: true
                        text: optItem.modelData
                        font.pixelSize: 13
                        font.weight: (tile.prop && optItem.index === tile.prop.index) ? Font.DemiBold : Font.Normal
                        color: (tile.prop && optItem.index === tile.prop.index) ? "#FFFFFF" : Theme.text
                        elide: Text.ElideRight
                        verticalAlignment: Text.AlignVCenter
                    }
                    Label {
                        visible: tile.prop && optItem.index === tile.prop.index
                        text: "✓"
                        font.pixelSize: 12
                        font.weight: Font.Bold
                        color: Theme.accent
                    }
                }
                background: Rectangle {
                    radius: Theme.radiusCompact
                    color: optItem.hovered ? Theme.accentSoft : "transparent"
                    Behavior on color { ColorAnimation { duration: 80 } }
                }
            }
        }
    }
}
