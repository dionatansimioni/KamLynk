import QtQuick
import QtQuick.Controls
import KamLynk

// Themed modal sheet with frosted glass or classic flat surface, dark scrim, and smooth transition.
Dialog {
    id: root
    modal: true
    anchors.centerIn: parent
    padding: 24
    topPadding: header ? 18 : 24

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
        visible: root.title.length > 0
        implicitHeight: visible ? titleLabel.implicitHeight + 28 : 0
        Label {
            id: titleLabel
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.leftMargin: 24
            anchors.rightMargin: 24
            anchors.topMargin: 20
            text: root.title
            font.pixelSize: 18
            font.weight: Font.Bold
            color: Theme.text
        }
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 1
            color: Theme.border
        }
    }
}
