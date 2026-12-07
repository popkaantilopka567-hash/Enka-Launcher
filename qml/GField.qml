import QtQuick

Rectangle {
    id: f
    property alias text: input.text
    property string placeholder
    property alias maximumLength: input.maximumLength
    signal accepted
    signal edited

    implicitHeight: 40
    implicitWidth: 200
    radius: 13
    color: Qt.rgba(0, 0, 0, input.activeFocus ? 0.38 : 0.28)
    border.width: 1
    border.color: input.activeFocus ? Theme.accent : Theme.stroke
    Behavior on border.color { ColorAnimation { duration: 120 } }

    TextInput {
        id: input
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 14
        verticalAlignment: Text.AlignVCenter
        color: Theme.text
        font.pixelSize: 14
        selectionColor: Theme.accent
        selectedTextColor: "#0b0b12"
        clip: true
        selectByMouse: true
        onAccepted: f.accepted()
        onTextEdited: f.edited()
    }
    Text {
        anchors.fill: input
        verticalAlignment: Text.AlignVCenter
        visible: input.text.length === 0
        text: f.placeholder
        color: Theme.dim
        font: input.font
        elide: Text.ElideRight
    }
}
