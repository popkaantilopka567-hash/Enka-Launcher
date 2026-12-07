import QtQuick
import QtQuick.Layouts

Item {
    id: page
    property string inst: win.modsInstance
    property bool browse: true
    property var installedList: []
    readonly property var current: inst.length ? Instances.get(inst) : ({})
    readonly property string loaderName: current.loader === "fabric" ? "Fabric" : current.loader === "quilt" ? "Quilt"
        : current.loader === "forge" ? "Forge" : current.loader === "neoforge" ? "NeoForge" : "Vanilla"

    function refreshInstalled() { installedList = Mods.installed(inst) }
    function runSearch() { if (inst.length) Mods.search(searchField.text, inst) }

    Component.onCompleted: {
        if (inst.length === 0) inst = Instances.firstId()
        refreshInstalled()
        if (browse) runSearch()
    }
    onInstChanged: { refreshInstalled(); if (browse) runSearch() }

    Connections { target: Mods; function onInstalledChanged() { page.refreshInstalled() } }

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        Flickable {
            Layout.fillWidth: true
            Layout.preferredHeight: 34
            contentWidth: chips.width
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            Row {
                id: chips
                spacing: 8
                Repeater {
                    model: Instances
                    delegate: GChip {
                        text: model.name + "  ·  " + model.version + (model.loader === "vanilla" ? "  (без модов)" : "")
                        checked: model.iid === page.inst
                        onClicked: page.inst = model.iid
                    }
                }
            }
        }

        RowLayout {
            spacing: 8
            GChip { text: "Каталог"; checked: page.browse; onClicked: { page.browse = true; page.runSearch() } }
            GChip { text: "Установлено (" + page.installedList.length + ")"; checked: !page.browse; onClicked: { page.browse = false; page.refreshInstalled() } }
            Text { text: "Modrinth · " + page.loaderName; color: Theme.dim; font.pixelSize: 12; Layout.leftMargin: 6 }
            Item { Layout.fillWidth: true }
            GField {
                id: searchField
                visible: page.browse
                Layout.preferredWidth: 220
                implicitHeight: 34
                radius: 17
                placeholder: "Поиск модов…  (Enter)"
                onAccepted: page.runSearch()
            }
            GButton { visible: !page.browse; text: "Папка модов"; enabled: page.inst.length > 0; onClicked: Mods.openFolder(page.inst) }
        }

        ListView {
            id: results
            visible: page.browse
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 8
            model: Mods
            boundsBehavior: Flickable.StopAtBounds
            delegate: Rectangle {
                width: results.width
                height: 74
                radius: 18
                color: Qt.rgba(1, 1, 1, rowMa.containsMouse ? 0.08 : 0.045)
                border.width: 1
                border.color: Theme.stroke
                MouseArea { id: rowMa; anchors.fill: parent; hoverEnabled: true }

                Rectangle {
                    id: iconBox
                    x: 11; y: 11
                    width: 52; height: 52; radius: 14
                    color: Qt.rgba(1, 1, 1, 0.08)
                    clip: true
                    Image {
                        anchors.fill: parent
                        source: model.icon
                        asynchronous: true
                        sourceSize.width: 104
                        sourceSize.height: 104
                        fillMode: Image.PreserveAspectCrop
                    }
                }
                Column {
                    anchors.left: iconBox.right
                    anchors.leftMargin: 14
                    anchors.right: installBtn.left
                    anchors.rightMargin: 14
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 3
                    Text {
                        width: parent.width
                        elide: Text.ElideRight
                        text: model.title + "   " + model.author + " · " + (model.downloads >= 1000000 ? (model.downloads / 1000000).toFixed(1) + " млн" : model.downloads >= 1000 ? Math.round(model.downloads / 1000) + " тыс." : model.downloads)
                        color: Theme.text
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                    }
                    Text {
                        width: parent.width
                        elide: Text.ElideRight
                        maximumLineCount: 2
                        wrapMode: Text.Wrap
                        text: model.desc
                        color: Theme.dim
                        font.pixelSize: 12
                    }
                }
                GButton {
                    id: installBtn
                    anchors.right: parent.right
                    anchors.rightMargin: 14
                    anchors.verticalCenter: parent.verticalCenter
                    text: Mods.installing ? "…" : "Установить"
                    primary: true
                    enabled: !Mods.installing
                    onClicked: Mods.install(model.pid, page.inst)
                }
            }
            Text {
                anchors.centerIn: parent
                visible: results.count === 0
                text: Instances.count === 0 ? "Сначала создайте сборку" : Mods.loading ? "Ищу…" : "Ничего не найдено"
                color: Theme.dim
                font.pixelSize: 14
            }
        }

        ListView {
            id: installedView
            visible: !page.browse
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 6
            model: page.installedList
            boundsBehavior: Flickable.StopAtBounds
            delegate: Rectangle {
                width: installedView.width
                height: 52
                radius: 16
                color: Qt.rgba(1, 1, 1, 0.045)
                border.width: 1
                border.color: Theme.stroke
                Text {
                    anchors.left: parent.left
                    anchors.leftMargin: 16
                    anchors.right: tog.left
                    anchors.rightMargin: 12
                    anchors.verticalCenter: parent.verticalCenter
                    elide: Text.ElideMiddle
                    text: modelData.name
                    color: modelData.enabled ? Theme.text : Theme.dim
                    font.pixelSize: 14
                }
                GSwitch {
                    id: tog
                    anchors.right: del.left
                    anchors.rightMargin: 12
                    anchors.verticalCenter: parent.verticalCenter
                    checked: modelData.enabled
                    onToggled: function (c) { Mods.setEnabled(page.inst, modelData.file, c) }
                }
                GButton {
                    id: del
                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    implicitHeight: 32
                    text: "Удалить"
                    danger: true
                    padding: 14
                    onClicked: Mods.remove(page.inst, modelData.file)
                }
            }
            Text {
                anchors.centerIn: parent
                visible: installedView.count === 0
                text: "Модов нет"
                color: Theme.dim
                font.pixelSize: 14
            }
        }
    }
}
