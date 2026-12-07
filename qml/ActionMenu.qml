import QtQuick
import QtQuick.Controls

// Small context menu. items: [{label: "Edit", danger: false}, ...]
Popup {
    id: m
    property var items: []
    signal triggered(int index)

    padding: 6
    width: 190
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    background: Rectangle {
        radius: 15
        color: Qt.rgba(0.06, 0.06, 0.09, 0.96)
        border.width: 1
        border.color: Theme.stroke
    }
    enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 100 } }
    exit: Transition { NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 80 } }

    contentItem: Column {
        spacing: 2
        Repeater {
            model: m.items
            delegate: Rectangle {
                width: m.availableWidth
                height: 36
                radius: 10
                color: ia.containsMouse ? Qt.rgba(1, 1, 1, 0.1) : "transparent"
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: parent.left
                    anchors.leftMargin: 12
                    text: modelData.label
                    font.pixelSize: 13
                    color: modelData.danger ? Theme.danger : Theme.text
                }
                MouseArea {
                    id: ia
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: { m.close(); m.triggered(index) }
                }
            }
        }
    }
}
