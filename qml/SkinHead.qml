import QtQuick

// Player head cut out of a skin texture (face + hat layer); falls back to the first letter.
Rectangle {
    id: h
    property string skin
    property string letter: "?"
    implicitWidth: 40
    implicitHeight: 40
    radius: 12
    color: Qt.rgba(1, 1, 1, 0.08)
    clip: true

    Text {
        anchors.centerIn: parent
        visible: face.status !== Image.Ready
        text: h.letter
        color: Theme.text
        font.pixelSize: h.height * 0.45
        font.family: Theme.head
        font.weight: Font.Bold
    }
    Image {
        id: face
        anchors.fill: parent
        source: h.skin
        sourceClipRect: Qt.rect(8, 8, 8, 8)
        smooth: false
        asynchronous: true
        visible: status === Image.Ready
    }
    Image {
        anchors.fill: parent
        source: h.skin
        sourceClipRect: Qt.rect(40, 8, 8, 8)
        smooth: false
        asynchronous: true
        visible: face.status === Image.Ready
    }
}
