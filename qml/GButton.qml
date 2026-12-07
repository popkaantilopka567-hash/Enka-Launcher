import QtQuick

Rectangle {
    id: b
    property string text
    property bool primary: false
    property bool danger: false
    property int padding: 20
    property string icon            // icon file name without extension, e.g. "calendar-add"
    signal clicked

    implicitWidth: row.implicitWidth + padding * 2
    implicitHeight: 38
    radius: height / 2
    opacity: enabled ? 1 : 0.4
    scale: ma.pressed ? 0.97 : 1
    border.width: primary ? 0 : 1
    border.color: danger ? Qt.rgba(1, 0.47, 0.5, 0.35) : Theme.stroke
    color: primary ? (ma.containsMouse ? Qt.lighter(Theme.accent, 1.1) : Theme.accent)
         : danger ? (ma.containsMouse ? Qt.rgba(1, 0.47, 0.5, 0.2) : Qt.rgba(1, 0.47, 0.5, 0.1))
         : (ma.containsMouse ? Qt.rgba(1, 1, 1, 0.16) : Qt.rgba(1, 1, 1, 0.08))

    Behavior on color { ColorAnimation { duration: 120 } }
    Behavior on scale { NumberAnimation { duration: 90 } }

    Row {
        id: row
        anchors.centerIn: parent
        spacing: 8
        Image {
            visible: b.icon.length > 0
            anchors.verticalCenter: parent.verticalCenter
            width: 16; height: 16
            sourceSize: Qt.size(32, 32)
            smooth: true
            opacity: b.primary ? 1 : 0.85
            source: b.icon.length ? "../assets/icons/" + b.icon + (b.primary ? "-dark" : "") + ".png" : ""
        }
        Text {
            id: label
            anchors.verticalCenter: parent.verticalCenter
            text: b.text
            font.pixelSize: 13
            font.weight: Font.DemiBold
            color: b.primary ? "#0b0b12" : b.danger ? Theme.danger : Theme.text
        }
    }
    MouseArea {
        id: ma
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: b.clicked()
    }
}
