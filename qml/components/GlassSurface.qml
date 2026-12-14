import QtQuick
import KamLynk

// GPU-accelerated translucent glass surface (falls back to flat panel in classic theme):
// - When backdropItem is set (modals, dropdowns, popups in Overlay), samples & blurs/refracts live backdrop.
// - When backdropItem is null (in-scene buttons/cards), renders procedural SDF bezel & Fresnel glass (zero RHI pass conflict).
Item {
    id: glass
    property real radius: Theme.radius
    property real blurRadius: 16.0
    property real refraction: 10.0
    property color tintColor: "#D614161C"
    property Item backdropItem: Theme.backdropItem

    readonly property bool glassEnabled: Theme.isGlass
    readonly property bool hasBackdrop: glassEnabled && backdropItem !== null && width > 2 && height > 2 && visible

    property rect sceneRect: Qt.rect(0, 0, width, height)
    function updateRect() {
        if (!glassEnabled || !backdropItem)
            return
        var pt = glass.mapToItem(backdropItem, 0, 0)
        sceneRect = Qt.rect(pt.x, pt.y, glass.width, glass.height)
        if (hasBackdrop)
            backdropSource.scheduleUpdate()
    }

    onXChanged: Qt.callLater(updateRect)
    onYChanged: Qt.callLater(updateRect)
    onWidthChanged: Qt.callLater(updateRect)
    onHeightChanged: Qt.callLater(updateRect)
    onVisibleChanged: if (visible) Qt.callLater(updateRect)
    onBackdropItemChanged: Qt.callLater(updateRect)
    onGlassEnabledChanged: if (glassEnabled) Qt.callLater(updateRect)
    Component.onCompleted: Qt.callLater(updateRect)

    // Classic KamLynk flat surface (zero GPU shaders)
    Rectangle {
        anchors.fill: parent
        visible: !glass.glassEnabled
        radius: glass.radius
        color: Theme.panel
        border.color: Theme.border
        border.width: 1
    }

    // Procedural SDF + Fresnel specular glass (for in-scene buttons/cards, no texture aliasing)
    ShaderEffect {
        anchors.fill: parent
        visible: glass.glassEnabled && !glass.hasBackdrop && width > 2 && height > 2
        property vector2d uSize: Qt.vector2d(glass.width, glass.height)
        property real uRadius: glass.radius
        property real uRefraction: glass.refraction
        property color uTint: glass.tintColor
        fragmentShader: "qrc:/qt/qml/KamLynk/qml/shaders/glass_surface.frag.qsb"
    }

    ShaderEffectSource {
        id: backdropSource
        visible: false
        live: false
        format: ShaderEffectSource.RGBA8
        textureSize: Qt.size(Math.max(1, Math.round(glass.width * 0.5)), Math.max(1, Math.round(glass.height * 0.5)))
        sourceItem: glass.hasBackdrop ? glass.backdropItem : null
        sourceRect: glass.sceneRect
        smooth: true
    }

    ShaderEffect {
        anchors.fill: parent
        visible: glass.hasBackdrop
        property variant source: backdropSource
        property vector2d uSize: Qt.vector2d(glass.width, glass.height)
        property real uRadius: glass.radius
        property real uBlurRadius: glass.blurRadius
        property real uRefraction: glass.refraction
        property color uTint: glass.tintColor
        fragmentShader: "qrc:/qt/qml/KamLynk/qml/shaders/glass_backdrop.frag.qsb"
    }
}
