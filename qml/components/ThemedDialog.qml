import QtQuick
import QtQuick.Controls
import KamLynk

// Themed modal sheet with frosted glass or classic flat surface, dark scrim, and smooth transition.
Dialog {
    id: root
    property bool showCloseButton: false
    modal: true
    anchors.centerIn: parent
    padding: 24
    topPadding: root.title.length > 0 ? 18 : 24

    Overlay.modal: Rectangle {
        color: "#9E000000"
        Behavior on opacity { NumberAnimation { duration: Theme.motionStandard } }
    }

    enter: Transition {
        ParallelAnimation {
            NumberAnimation { property: "opacity"; from: 0.0; to: 1.0; duration: Theme.motionStandard; easing.type: Easing.OutCubic }
            NumberAnimation { property: "scale"; from: 0.94; to: 1.0; duration: Theme.motionStandard; easing.type: Easing.OutBack }
        }
    }
    exit: Transition {
        ParallelAnimation {
            NumberAnimation { property: "opacity"; from: 1.0; to: 0.0; duration: Theme.motionQuick; easing.type: Easing.InCubic }
            NumberAnimation { property: "scale"; from: 1.0; to: 0.96; duration: Theme.motionQuick; easing.type: Easing.InCubic }
        }
    }

    background: GlassSurface {
        radius: Theme.radiusContainer
        blurRadius: 18.0
        refraction: 12.0
        tintColor: "#D814161C"
    }

    header: Item {
        visible: root.title.length > 0 || root.showCloseButton
        implicitHeight: root.title.length > 0 ? titleLabel.implicitHeight + 28 : 0
        z: 10

        Label {
            id: titleLabel
            visible: root.title.length > 0
            anchors.left: parent.left
            anchors.right: closeBtn.visible ? closeBtn.left : parent.right
            anchors.top: parent.top
            anchors.leftMargin: 24
            anchors.rightMargin: closeBtn.visible ? 12 : 24
            anchors.topMargin: 20
            text: root.title
            font.pixelSize: 18
            font.weight: Font.Bold
            color: Theme.text
            elide: Text.ElideRight
        }

        AbstractButton {
            id: closeBtn
            objectName: "dialogCloseButton"
            visible: root.showCloseButton
            width: 30
            height: 30
            anchors.right: parent.right
            anchors.rightMargin: 16
            y: root.title.length > 0 ? titleLabel.y + (titleLabel.height - height) / 2 : 14
            hoverEnabled: true
            focusPolicy: Qt.NoFocus
            onClicked: root.reject()

            scale: down ? 0.92 : 1.0
            Behavior on scale { NumberAnimation { duration: Theme.motionQuick; easing.type: Easing.OutCubic } }

            ToolTip.visible: hovered
            ToolTip.text: qsTr("Fechar")
            ToolTip.delay: 500

            background: Rectangle {
                radius: width / 2
                color: closeBtn.down ? Theme.borderStrong
                     : closeBtn.hovered ? Theme.panelRaised : (Theme.isGlass ? "#26FFFFFF" : Theme.panelRaised)
                border.color: closeBtn.hovered ? Theme.borderStrong : Theme.border
                border.width: 1
                Behavior on color { ColorAnimation { duration: Theme.motionQuick } }
            }

            contentItem: Label {
                text: "✕"
                font.pixelSize: 13
                font.weight: Font.DemiBold
                color: closeBtn.hovered ? Theme.text : Theme.textDim
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }

        Rectangle {
            visible: root.title.length > 0
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 1
            color: Theme.border
        }
    }
}
