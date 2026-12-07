import QtQuick

Rectangle {
    id: c
    property string text
    property bool checked: false
    signal clicked

    implicitWidth: label.implicitWidth + 28
    implicitHeight: 32
    radius: height / 2
    color: checked ? Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.22)
                   : (ma.containsMouse ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(1, 1, 1, 0.06))
    border.width: 1
    border.color: checked ? Theme.accent : Theme.stroke
    Behavior on color { ColorAnimation { duration: 120 } }
    Behavior on border.color { ColorAnimation { duration: 120 } }

    Text {
        id: label
        anchors.centerIn: parent
        text: c.text
        font.pixelSize: 13
        font.weight: c.checked ? Font.DemiBold : Font.Normal
        color: c.checked ? Theme.accent : Theme.text
    }
    MouseArea {
        id: ma
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: c.clicked()
    }
}
