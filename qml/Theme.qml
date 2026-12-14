pragma Singleton
import QtQuick

QtObject {
    // Active theme: "classic" (original KamLynk look, default) or "glass" (Studio Glass).
    property string mode: "classic"
    readonly property bool isGlass: mode === "glass"

    // Semantic color tokens (switch dynamically with Theme.mode)
    readonly property color background: isGlass ? "#0B0C0E" : "#111214"
    readonly property color panel: isGlass ? "#14161A" : "#1b1d21"
    readonly property color panelRaised: isGlass ? "#1D2026" : "#24272c"
    readonly property color glassFill: "#CC181A20"
    readonly property color glassFillSoft: "#A616181D"
    readonly property color glassBorder: "#2EFFFFFF"
    readonly property color glassSpecular: "#1AFFFFFF"
    readonly property color border: isGlass ? "#1CFFFFFF" : "#2f333a"
    readonly property color borderStrong: isGlass ? "#38FFFFFF" : "#454a53"
    readonly property color accentSoft: isGlass ? "#2E0A84FF" : "#33ff7a1a"
    readonly property color text: isGlass ? "#F5F5F7" : "#eceef1"
    readonly property color textDim: isGlass ? "#8E8E93" : "#9097a1"
    readonly property color accent: isGlass ? "#0A84FF" : "#ff7a1a"
    readonly property color record: isGlass ? "#FF3B30" : "#e5322d"
    readonly property color ok: isGlass ? "#30D158" : "#3ecf8e"
    readonly property color warn: isGlass ? "#FF9F0A" : "#ffb020"

    // Absolute URL of a bundled icon (qml/icons/<name>.svg), valid from any component.
    function icon(name) { return "qrc:/qt/qml/KamLynk/qml/icons/" + name + ".svg" }

    // Concentric radii & modular spacing
    readonly property int radiusContainer: isGlass ? 20 : 10
    readonly property int radius: isGlass ? 14 : 10
    readonly property int radiusControl: isGlass ? 10 : 8
    readonly property int radiusCompact: isGlass ? 8 : 6
    readonly property int spacing: 12
    readonly property int spacingLg: 20
    readonly property int spacingSm: 8

    // Motion physics timings (ms)
    readonly property int motionQuick: 120
    readonly property int motionStandard: 240

    // Live backdrop root item for overlays/modals, and ambient studio layer for in-scene cards/buttons.
    property Item backdropItem: null
    property Item ambientItem: null
}
