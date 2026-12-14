import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import KamLynk.Backend
import KamLynk

// App preferences. Each change applies immediately and is remembered.
ThemedDialog {
    id: dialog
    objectName: "settingsDialog"
    title: qsTr("Configurações")
    width: Math.min(440, parent ? parent.width - 48 : 440)
    footer: DialogButtonBox {
        background: Item {}
        ThemedButton {
            text: qsTr("Fechar")
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 4

        Label {
            text: qsTr("Idioma")
            font.pixelSize: 15
            font.weight: Font.DemiBold
            color: Theme.text
        }
        ButtonGroup { id: languageGroup }
        Repeater {
            model: Language.options
            RadioButton {
                required property var modelData
                objectName: "language_" + (modelData.code || "system")
                Layout.fillWidth: true
                text: modelData.name
                checked: Language.choice === modelData.code
                ButtonGroup.group: languageGroup
                onClicked: Language.choice = modelData.code
            }
        }

        Label {
            Layout.topMargin: 12
            text: qsTr("Aparência")
            font.pixelSize: 15
            font.weight: Font.DemiBold
            color: Theme.text
        }
        ButtonGroup { id: themeGroup }
        RadioButton {
            objectName: "theme_classic"
            Layout.fillWidth: true
            text: qsTr("Padrão (KamLynk)")
            checked: Camera.theme === "classic"
            ButtonGroup.group: themeGroup
            onClicked: Camera.theme = "classic"
        }
        RadioButton {
            objectName: "theme_glass"
            Layout.fillWidth: true
            text: qsTr("Estúdio Glass")
            checked: Camera.theme === "glass"
            ButtonGroup.group: themeGroup
            onClicked: Camera.theme = "glass"
        }

        Label {
            Layout.topMargin: 12
            text: qsTr("Depuração")
            font.pixelSize: 15
            font.weight: Font.DemiBold
            color: Theme.text
        }
        ThemedSwitch {
            objectName: "debugLogSwitch"
            Layout.fillWidth: true
            text: qsTr("Registrar log de depuração")
            checked: DebugLog.enabled
            onToggled: DebugLog.enabled = checked
        }
        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            color: Theme.textDim
            font.pixelSize: 12
            text: qsTr("Grava o que o app faz em um arquivo, para enviar junto com relatos de problemas. "
                       + "Continua ligado depois de reabrir o app. Arquivo: %1").arg(DebugLog.filePath)
        }
        ThemedButton {
            objectName: "openLogFolder"
            visible: DebugLog.enabled
            text: qsTr("Abrir pasta do log")
            onClicked: DebugLog.openFolder()
        }
    }
}
