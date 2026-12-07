import QtQuick

Item {
    id: t
    property string name
    property string version
    property string loader
    property real playtime
    property int colorIdx
    property bool active: false   // this instance is starting / running
    signal play
    signal menu(real x, real y)

    readonly property real hue: ((colorIdx * 0.137) % 1)
    readonly property bool hot: tileMa.containsMouse || playMa.containsMouse

    y: hot ? -3 : 0
    Behavior on y { NumberAnimation { duration: 140; easing.type: Easing.OutCubic } }

    GlassCard {
        anchors.fill: parent
        radius: 20
        color: t.hot ? Qt.rgba(0.07, 0.07, 0.11, 0.62) : Theme.glass
        Behavior on color { ColorAnimation { duration: 140 } }
    }

    // cover: two-stop gradient + soft light blobs (a tiny mesh of its own)
    Rectangle {
        id: cover
        x: 8; y: 8
        width: parent.width - 16
        height: 104
        radius: 14
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.hsla(t.hue, 0.72, 0.52, 1) }
            GradientStop { position: 1.0; color: Qt.hsla((t.hue + 0.14) % 1, 0.78, 0.36, 1) }
        }
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: Qt.hsla((t.hue + 0.5) % 1, 0.9, 0.7, 0.0) }
                GradientStop { position: 1.0; color: Qt.hsla((t.hue + 0.5) % 1, 0.9, 0.7, 0.38) }
            }
        }
        Text {
            anchors.centerIn: parent
            text: t.name.length > 0 ? t.name.charAt(0).toUpperCase() : "?"
            font.pixelSize: 54
            font.weight: Font.Bold
            color: Qt.rgba(1, 1, 1, 0.92)
        }
    }

    MouseArea {
        id: tileMa
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        cursorShape: Qt.PointingHandCursor
        onClicked: function (m) {
            if (m.button === Qt.RightButton) t.menu(m.x, m.y)
            else t.play()
        }
    }

    // play button
    Rectangle {
        id: playBtn
        width: 40; height: 40; radius: 20
        anchors.right: cover.right
        anchors.bottom: cover.bottom
        anchors.margins: 8
        color: Theme.accent
        opacity: (t.hot || t.active) ? 1 : 0
        scale: (t.hot || t.active) ? 1 : 0.7
        Behavior on opacity { NumberAnimation { duration: 140 } }
        Behavior on scale { NumberAnimation { duration: 160; easing.type: Easing.OutBack } }
        Image {
            anchors.centerIn: parent
            anchors.horizontalCenterOffset: 1
            width: 18; height: 18
            sourceSize: Qt.size(36, 36)
            smooth: true
            source: "../assets/icons/caret-right-dark.png"
        }
        MouseArea {
            id: playMa
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: t.play()
        }
    }

    // menu button
    Rectangle {
        anchors.right: cover.right
        anchors.top: cover.top
        anchors.margins: 8
        width: 28; height: 28; radius: 14
        color: Qt.rgba(0, 0, 0, 0.35)
        opacity: t.hot ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: 140 } }
        Text { anchors.centerIn: parent; text: "•••"; color: "white"; font.pixelSize: 9; font.letterSpacing: 1 }
        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: function (m) { var p = mapToItem(t, m.x, m.y); t.menu(p.x, p.y) }
        }
    }

    Column {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: cover.bottom
        anchors.margins: 14
        anchors.topMargin: 12
        spacing: 3
        Text {
            width: parent.width
            text: t.name
            elide: Text.ElideRight
            font.pixelSize: 15
            font.weight: Font.DemiBold
            color: Theme.text
        }
        Text {
            width: parent.width
            text: t.version + "  ·  " + (t.loader === "fabric" ? "Fabric" : "Vanilla")
            elide: Text.ElideRight
            font.pixelSize: 12
            color: Theme.dim
        }
        Text {
            width: parent.width
            text: Instances.formatPlaytime(t.playtime)
            font.pixelSize: 12
            color: Theme.dim
        }
    }
}
