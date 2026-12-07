import QtQuick
import QtQuick.Controls

// Styled modal popup. Set `contentItem` (and `dialogWidth`) at the call site.
Popup {
    id: d
    property int dialogWidth: 520

    modal: true
    dim: true
    padding: 24
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    anchors.centerIn: Overlay.overlay
    width: Math.min(dialogWidth, (Overlay.overlay ? Overlay.overlay.width : dialogWidth) - 32)

    Overlay.modal: Rectangle { color: Qt.rgba(0, 0, 0, 0.55); radius: 30 }

    background: Rectangle {
        radius: 26
        color: Qt.rgba(0.04, 0.05, 0.06, 0.97)
        border.width: 1
        border.color: Theme.stroke
    }
    enter: Transition {
        ParallelAnimation {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 160 }
            NumberAnimation { property: "scale"; from: 0.96; to: 1; duration: 200; easing.type: Easing.OutCubic }
        }
    }
    exit: Transition {
        NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 110 }
    }
}
