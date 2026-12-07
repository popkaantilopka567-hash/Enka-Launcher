import QtQuick
import QtQuick.Layouts

Item {
    id: page
    signal openMods(string id)
    signal openConsole

    ColumnLayout {
        anchors.fill: parent
        spacing: 18

        RowLayout {
            Layout.fillWidth: true
            Column {
                Text { text: "Instances"; color: Theme.text; font.pixelSize: 28; font.weight: Font.Bold; font.family: Theme.head }
                Text {
                    text: Instances.count === 0 ? "Nothing here yet" : Instances.count + (Instances.count === 1 ? " instance" : " instances")
                    color: Theme.dim
                    font.pixelSize: 13
                }
            }
            Item { Layout.fillWidth: true }
            GButton { text: "New instance"; icon: "calendar-add"; primary: true; onClicked: newDialog.open() }
        }

        GridView {
            id: grid
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: Instances
            readonly property int cols: Math.max(1, Math.floor(width / 230))
            cellWidth: Math.floor(width / cols)
            cellHeight: 214
            boundsBehavior: Flickable.StopAtBounds

            delegate: Item {
                width: grid.cellWidth
                height: grid.cellHeight
                InstanceTile {
                    anchors.fill: parent
                    anchors.margins: 8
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
    }

    // empty state
    Column {
        anchors.centerIn: parent
        visible: Instances.count === 0
        spacing: 10
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "No instances yet"
            color: Theme.text
            font.pixelSize: 20
            font.weight: Font.DemiBold
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "Create one to pick a Minecraft version and loader."
            color: Theme.dim
            font.pixelSize: 13
        }
    }

    ActionMenu {
        id: menu
        property string target
        items: [{label: "Play", danger: false}, {label: "Mods", danger: false},
                {label: "Open folder", danger: false}, {label: "Edit", danger: false},
                {label: "Delete", danger: true}]
        function popup0(p) {
            x = Math.min(p.x, page.width - width - 4)
            y = Math.min(p.y, page.height - 220)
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

    NewInstanceDialog { id: newDialog }
    EditInstanceDialog { id: editDialog }

    GDialog {
        id: confirm
        property string target
        dialogWidth: 380
        contentItem: Column {
            spacing: 16
            Text { text: "Delete instance?"; color: Theme.text; font.pixelSize: 18; font.weight: Font.DemiBold; font.family: Theme.head }
            Text {
                width: parent.width
                wrapMode: Text.Wrap
                text: "All of its worlds, mods and settings will be permanently removed."
                color: Theme.dim
                font.pixelSize: 13
            }
            Row {
                spacing: 10
                anchors.right: parent.right
                GButton { text: "Cancel"; onClicked: confirm.close() }
                GButton { text: "Delete"; danger: true; onClicked: { Instances.remove(confirm.target); confirm.close() } }
            }
        }
    }
}
