import QtQuick

// Pastel rounded square with the name underneath (reference style).
Item {
    id: t
    property string name
    property string version
    property string loader
    property real playtime
    property int colorIdx
    property bool active: false
    signal play
    signal menu(real x, real y)

    readonly property bool hot: ma.containsMouse
    readonly property string loaderName: loader === "fabric" ? "Fabric" : loader === "quilt" ? "Quilt"
                                       : loader === "forge" ? "Forge" : loader === "neoforge" ? "NeoForge" : "Vanilla"

    Rectangle {
        id: box
        width: 94; height: 94
        radius: 22
        anchors.horizontalCenter: parent.horizontalCenter
        y: t.hot ? 2 : 6
        color: Theme.tile(t.colorIdx)
        Behavior on y { NumberAnimation { duration: 140; easing.type: Easing.OutCubic } }

        Rectangle {   // soft top sheen
            anchors.fill: parent
            radius: parent.radius
            gradient: Gradient {
                GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.28) }
                GradientStop { position: 0.6; color: Qt.rgba(1, 1, 1, 0.0) }
            }
        }
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: Qt.rgba(0, 0, 0, 0.32)
            opacity: (t.hot || t.active) ? 1 : 0
            Behavior on opacity { NumberAnimation { duration: 140 } }
        }
        Image {
            anchors.centerIn: parent
            anchors.horizontalCenterOffset: 2
            width: 30; height: 30
            sourceSize: Qt.size(60, 60)
            smooth: true
            opacity: (t.hot || t.active) ? 1 : 0
            scale: (t.hot || t.active) ? 1 : 0.7
            source: "../assets/icons/caret-right.png"
            Behavior on opacity { NumberAnimation { duration: 140 } }
            Behavior on scale { NumberAnimation { duration: 160; easing.type: Easing.OutBack } }
        }
        Rectangle {   // loader badge
            visible: t.loader !== "vanilla"
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 6
            height: 18
            width: badge.implicitWidth + 12
            radius: 9
            color: Qt.rgba(0, 0, 0, 0.45)
            Text { id: badge; anchors.centerIn: parent; text: t.loaderName; color: "white"; font.pixelSize: 10; font.weight: Font.DemiBold }
        }
    }

    Text {
        id: nameText
        anchors.top: box.bottom
        anchors.topMargin: 8
        anchors.horizontalCenter: parent.horizontalCenter
        width: parent.width - 8
        horizontalAlignment: Text.AlignHCenter
        elide: Text.ElideRight
        text: t.name
        color: Theme.text
        font.pixelSize: 14
    }
    Text {
        anchors.top: nameText.bottom
        anchors.topMargin: 2
        anchors.horizontalCenter: parent.horizontalCenter
        width: parent.width - 8
        horizontalAlignment: Text.AlignHCenter
        elide: Text.ElideRight
        text: t.version
        color: Theme.dim
        font.pixelSize: 12
    }

    MouseArea {
        id: ma
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        cursorShape: Qt.PointingHandCursor
        onClicked: function (m) {
            if (m.button === Qt.RightButton) t.menu(m.x, m.y)
            else t.play()
        }
    }
}
