import QtQuick

// Frosted-glass panel: translucent dark fill + top sheen + hairline border.
Rectangle {
    radius: 22
    color: Theme.glass
    border.width: 1
    border.color: Theme.stroke

    Rectangle {
        anchors.fill: parent
        anchors.margins: 1
        radius: parent.radius - 1
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.07) }
            GradientStop { position: 0.5; color: Qt.rgba(1, 1, 1, 0.0) }
        }
    }
}
