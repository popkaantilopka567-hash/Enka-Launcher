import QtQuick
import QtQuick.Layouts

GDialog {
    id: dlg
    dialogWidth: 460
    property string target
    property int memory: 0
    property int colorIdx: 0

    function load(id) {
        var i = Instances.get(id)
        target = id
        nameField.text = i.name
        memory = i.memoryMb
        colorIdx = i.color
    }

    contentItem: ColumnLayout {
        spacing: 14
        Text { text: "Edit instance"; color: Theme.text; font.pixelSize: 21; font.weight: Font.DemiBold; font.family: Theme.head }

        GField { id: nameField; Layout.fillWidth: true; placeholder: "Name" }

        Text { text: "Accent colour"; color: Theme.dim; font.pixelSize: 12 }
        Flow {
            Layout.fillWidth: true
            spacing: 8
            Repeater {
                model: 12
                delegate: Rectangle {
                    width: 30; height: 30; radius: 15
                    readonly property int idx: index * 5 + 1
                    color: Qt.hsla(((idx * 0.137) % 1), 0.72, 0.5, 1)
                    border.width: dlg.colorIdx === idx ? 2 : 0
                    border.color: "white"
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: dlg.colorIdx = parent.idx }
                }
            }
        }

        RowLayout {
            Text { text: "Memory"; color: Theme.dim; font.pixelSize: 12 }
            Item { Layout.fillWidth: true }
            Text {
                text: dlg.memory === 0 ? "Global default (" + Config.memoryMb + " MB)" : dlg.memory + " MB"
                color: Theme.text
                font.pixelSize: 13
            }
        }
        GSlider {
            Layout.fillWidth: true
            from: 0; to: 16384; stepSize: 256
            value: dlg.memory
            onMoved: function (v) { dlg.memory = v }
        }

        RowLayout {
            Layout.topMargin: 6
            Item { Layout.fillWidth: true }
            GButton { text: "Cancel"; onClicked: dlg.close() }
            GButton {
                text: "Save"
                primary: true
                onClicked: { Instances.update(dlg.target, nameField.text, dlg.memory, dlg.colorIdx); dlg.close() }
            }
        }
    }
}
