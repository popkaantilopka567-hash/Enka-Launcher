import QtQuick

// Animated mesh gradient. Rendered at half resolution into a layer and upscaled
// smoothly (a gradient hides it), which roughly quarters the GPU cost.
Item {
    id: root
    property real t: 0

    Rectangle { anchors.fill: parent; color: Theme.base }

    // photo-style dark mesh background (provided asset); the live shader is blended on top
    Image {
        anchors.fill: parent
        visible: Config.bgImage
        source: "../assets/bg.jpg"
        fillMode: Image.PreserveAspectCrop
        smooth: true
        asynchronous: true
        cache: false
    }

    Item {
        anchors.fill: parent
        opacity: Config.bgImage ? 0.5 : 1
        Behavior on opacity { NumberAnimation { duration: 300 } }
        layer.enabled: true
        layer.smooth: true
        layer.textureSize: Qt.size(Math.max(1, Math.round(width / 2)), Math.max(1, Math.round(height / 2)))

        ShaderEffect {
            anchors.fill: parent
            property real time: root.t
            property real aspect: width / Math.max(1, height)
            property color base: Theme.base
            property color c0: Theme.c0
            property color c1: Theme.c1
            property color c2: Theme.c2
            property color c3: Theme.c3
            Behavior on base { ColorAnimation { duration: 700 } }
            Behavior on c0 { ColorAnimation { duration: 700 } }
            Behavior on c1 { ColorAnimation { duration: 700 } }
            Behavior on c2 { ColorAnimation { duration: 700 } }
            Behavior on c3 { ColorAnimation { duration: 700 } }
            fragmentShader: "qrc:/mesh.frag.qsb"
        }
    }

    // ~30 fps drift; fully idle when the window is not active or animations are off
    Timer {
        interval: 33
        repeat: true
        running: Config.animations && Qt.application.state === Qt.ApplicationActive
        onTriggered: root.t += 0.033
    }
}
