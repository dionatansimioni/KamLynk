import QtQuick
import QtQuick.Controls
import KamLynk.Backend
import KamLynk

// Camera record button with glass/flat bezel, active rim & circle-to-squircle morph.
AbstractButton {
    id: button
    objectName: "recordButton"
    readonly property bool recording: Camera.recording
    implicitWidth: 74
    implicitHeight: 74
    hoverEnabled: true

    ToolTip.visible: hovered
    ToolTip.text: recording ? qsTr("Parar gravação (R)") : qsTr("Gravar vídeo (R)")
    ToolTip.delay: 600

    onClicked: Camera.toggleRecording()

    scale: button.down ? 0.92 : (button.hovered ? 1.03 : 1.0)
    Behavior on scale { NumberAnimation { duration: Theme.motionQuick; easing.type: Easing.OutCubic } }

    background: Item {
        GlassSurface {
            anchors.fill: parent
            backdropItem: null
            radius: width / 2
            refraction: 8.0
            tintColor: button.recording ? "#44FF3B30"
                     : button.hovered ? "#CC282C36" : "#B41C1F26"
        }

        Rectangle {
            anchors.fill: parent
            radius: width / 2
            color: "transparent"
            border.width: 2.5
            border.color: button.recording ? "#CCFF3B30"
                        : button.hovered ? "#E6FFFFFF" : "#80FFFFFF"
            Behavior on border.color { ColorAnimation { duration: Theme.motionQuick } }
        }

        Rectangle {
            anchors.centerIn: parent
            width: button.recording ? parent.width * 0.36 : parent.width * 0.72
            height: width
            radius: button.recording ? 8 : width / 2
            color: Theme.record
            Behavior on width { NumberAnimation { duration: Theme.motionStandard; easing.type: Easing.OutBack } }
            Behavior on radius { NumberAnimation { duration: Theme.motionStandard; easing.type: Easing.OutCubic } }

            // Subtle inner top specular highlight
            Rectangle {
                anchors.fill: parent
                radius: parent.radius
                gradient: Gradient {
                    GradientStop { position: 0.0; color: "#33FFFFFF" }
                    GradientStop { position: 0.45; color: "#00FFFFFF" }
                    GradientStop { position: 1.0; color: "#22000000" }
                }
            }
        }
    }
    contentItem: Item {}
}
