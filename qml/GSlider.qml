import QtQuick

Item {
    id: s
    property real from: 0
    property real to: 100
    property real stepSize: 1
    property real value: 0
    signal moved(real value)

    implicitHeight: 28
    implicitWidth: 240

    readonly property real ratio: to > from ? (value - from) / (to - from) : 0

    function setFromX(x) {
        var r = Math.max(0, Math.min(1, x / track.width))
        var v = from + r * (to - from)
        v = Math.round(v / stepSize) * stepSize
        v = Math.max(from, Math.min(to, v))
        if (v !== value) { value = v; moved(v) }
    }

    Rectangle {
        id: track
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        height: 6
        radius: 3
        color: Qt.rgba(1, 1, 1, 0.12)
        Rectangle {
            width: parent.width * s.ratio
            height: parent.height
            radius: 3
            color: Theme.accent
        }
    }
    Rectangle {
        x: track.width * s.ratio - width / 2
        anchors.verticalCenter: parent.verticalCenter
        width: 18; height: 18; radius: 9
        color: "white"
        scale: ma.pressed ? 1.15 : 1
        Behavior on scale { NumberAnimation { duration: 90 } }
    }
    MouseArea {
        id: ma
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onPressed: function (m) { s.setFromX(m.x) }
        onPositionChanged: function (m) { if (pressed) s.setFromX(m.x) }
    }
}
