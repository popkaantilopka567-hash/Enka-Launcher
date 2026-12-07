import QtQuick

// Text filled with a horizontal two-colour gradient.
Item {
    id: g
    property string text
    property int pixelSize: 40
    property color c1: Theme.accent
    property color c2: Theme.accent2
    implicitWidth: t.implicitWidth
    implicitHeight: t.implicitHeight
    width: implicitWidth
    height: implicitHeight

    Text {
        id: t
        text: g.text
        font.pixelSize: g.pixelSize
        font.family: Theme.head
        font.weight: Font.Bold
        color: "white"
    }
    ShaderEffectSource { id: ses; sourceItem: t; hideSource: true; live: true }
    ShaderEffect {
        anchors.fill: parent
        property variant src: ses
        property color c1: g.c1
        property color c2: g.c2
        fragmentShader: "qrc:/gradtext.frag.qsb"
    }
}
