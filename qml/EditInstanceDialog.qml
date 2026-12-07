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
        Text { text: "Изменить сборку"; color: Theme.text; font.pixelSize: 22; font.weight: Font.Bold; font.family: Theme.head }

        GField { id: nameField; Layout.fillWidth: true; placeholder: "Название" }

        Text { text: "Цвет плитки"; color: Theme.dim; font.pixelSize: 12 }
        Flow {
            Layout.fillWidth: true
            spacing: 10
            Repeater {
                model: 8
                delegate: Rectangle {
                    width: 34; height: 34; radius: 12
                    color: Theme.tile(index)
                    border.width: dlg.colorIdx % 8 === index ? 2 : 0
                    border.color: "white"
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: dlg.colorIdx = index }
                }
            }
        }

        RowLayout {
            Text { text: "Память"; color: Theme.dim; font.pixelSize: 12 }
            Item { Layout.fillWidth: true }
            Text {
                text: dlg.memory === 0 ? "Как в настройках (" + Config.memoryMb + " МБ)" : dlg.memory + " МБ"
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
            GButton { text: "Отмена"; onClicked: dlg.close() }
            GButton {
                text: "Сохранить"
                primary: true
                onClicked: { Instances.update(dlg.target, nameField.text, dlg.memory, dlg.colorIdx); dlg.close() }
            }
        }
    }
}
