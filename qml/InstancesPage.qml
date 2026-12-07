import QtQuick
import QtQuick.Layouts

Item {
    id: page
    signal openMods(string id)
    signal openConsole

    GridView {
        id: grid
        anchors.fill: parent
        anchors.leftMargin: 6
        clip: true
        model: Instances
        readonly property int cols: Math.max(1, Math.floor(width / 150))
        cellWidth: Math.floor(width / cols)
        cellHeight: 152
        boundsBehavior: Flickable.StopAtBounds

        delegate: Item {
            width: grid.cellWidth
            height: grid.cellHeight
            InstanceTile {
                anchors.fill: parent
                anchors.margins: 4
                name: model.name
                version: model.version
                loader: model.loader
                playtime: model.playtime
                colorIdx: model.colorIdx
                active: Game.busy && Game.activeId === model.iid
                onPlay: { if (!Game.busy) { Game.launch(model.iid); page.openConsole() } }
                onMenu: function (x, y) {
                    menu.target = model.iid
                    menu.popup0(mapToItem(page, x, y))
                }
            }
        }
    }

    Column {
        anchors.centerIn: parent
        visible: Instances.count === 0
        spacing: 8
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "Пока нет сборок"
            color: Theme.text
            font.pixelSize: 20
            font.family: Theme.head
            font.weight: Font.Bold
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "Нажмите на значок календаря слева, чтобы создать первую"
            color: Theme.dim
            font.pixelSize: 13
        }
    }

    ActionMenu {
        id: menu
        property string target
        items: [{label: "Играть", danger: false}, {label: "Моды", danger: false},
                {label: "Открыть папку", danger: false}, {label: "Изменить", danger: false},
                {label: "Удалить", danger: true}]
        function popup0(p) {
            x = Math.max(0, Math.min(p.x, page.width - width - 4))
            y = Math.max(0, Math.min(p.y, page.height - 230))
            open()
        }
        onTriggered: function (i) {
            if (i === 0 && !Game.busy) { Game.launch(target); page.openConsole() }
            else if (i === 1) page.openMods(target)
            else if (i === 2) Instances.openFolder(target)
            else if (i === 3) { editDialog.load(target); editDialog.open() }
            else if (i === 4) { confirm.target = target; confirm.open() }
        }
    }

    EditInstanceDialog { id: editDialog }

    GDialog {
        id: confirm
        property string target
        dialogWidth: 380
        contentItem: Column {
            spacing: 16
            Text { text: "Удалить сборку?"; color: Theme.text; font.pixelSize: 20; font.weight: Font.Bold; font.family: Theme.head }
            Text {
                width: parent.width
                wrapMode: Text.Wrap
                text: "Миры, моды и настройки этой сборки будут удалены без возможности восстановления."
                color: Theme.dim
                font.pixelSize: 13
            }
            Row {
                spacing: 10
                anchors.right: parent.right
                GButton { text: "Отмена"; onClicked: confirm.close() }
                GButton { text: "Удалить"; danger: true; onClicked: { Instances.remove(confirm.target); confirm.close() } }
            }
        }
    }
}
