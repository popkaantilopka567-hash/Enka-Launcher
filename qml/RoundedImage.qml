import QtQuick

// Background image: cover-fitted, rounded, slowly drifting; recoloured by the theme tint.
Item {
    id: r
    property url source
    property real radius: 26
    property real t: 0

    Image {
        id: img
        source: r.source
        visible: false
        asynchronous: true
        smooth: true
        mipmap: true
    }
    ShaderEffect {
        anchors.fill: parent
        property variant src: img
        property vector2d size: Qt.vector2d(width, height)
        property vector2d imgSize: Qt.vector2d(img.implicitWidth, img.implicitHeight)
        property real radius: r.radius
        property real time: r.t
        property color tint: Theme.tint
        property real tintAmount: Theme.tintAmount
        fragmentShader: "qrc:/rounded.frag.qsb"
    }
    // ~30 fps drift; idle when animations are off or the window is in the background
    Timer {
        interval: 33
        repeat: true
        running: Config.animations && Qt.application.state === Qt.ApplicationActive
        onTriggered: r.t += 0.033
    }
}
