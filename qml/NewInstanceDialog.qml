import QtQuick
import QtQuick.Layouts

GDialog {
    id: dlg
    dialogWidth: 580
    property string selected: ""
    property string loader: "vanilla"
    signal created

    readonly property var loaders: [["vanilla", "Vanilla"], ["fabric", "Fabric"], ["quilt", "Quilt"],
                                    ["forge", "Forge"], ["neoforge", "NeoForge"]]
    function recheck() { Loaders.check(loader, selected) }
    onSelectedChanged: recheck()
    onLoaderChanged: recheck()

    onAboutToShow: {
        nameField.text = ""
        Versions.search = ""
        searchField.text = ""
        Versions.filter = "release"
        selected = Versions.latestRelease
        loader = "vanilla"
    }

    contentItem: ColumnLayout {
        spacing: 14

        Text { text: "Новая сборка"; color: Theme.text; font.pixelSize: 22; font.weight: Font.Bold; font.family: Theme.head }

        GField { id: nameField; Layout.fillWidth: true; placeholder: "Название (необязательно)" }

        RowLayout {
            spacing: 8
            GChip { text: "Релизы"; checked: Versions.filter === "release"; onClicked: Versions.filter = "release" }
            GChip { text: "Снапшоты"; checked: Versions.filter === "snapshot"; onClicked: Versions.filter = "snapshot" }
            GChip { text: "Старые"; checked: Versions.filter === "old"; onClicked: Versions.filter = "old" }
            Item { Layout.fillWidth: true }
            GField {
                id: searchField
                Layout.preferredWidth: 160
                implicitHeight: 32
                radius: 16
                placeholder: "Поиск…"
                onEdited: Versions.search = text
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 190
            radius: 16
            color: Qt.rgba(0, 0, 0, 0.35)
            border.width: 1
            border.color: Theme.stroke
            clip: true

            ListView {
                id: list
                anchors.fill: parent
                anchors.margins: 4
                model: Versions
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                delegate: Rectangle {
                    width: list.width
                    height: 34
                    radius: 10
                    readonly property bool sel: model.vid === dlg.selected
                    color: sel ? Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.2)
                               : (ma.containsMouse ? Qt.rgba(1, 1, 1, 0.07) : "transparent")
                    Text {
                        x: 12
                        anchors.verticalCenter: parent.verticalCenter
                        text: model.vid
                        color: parent.sel ? Theme.accent : Theme.text
                        font.pixelSize: 14
                        font.weight: parent.sel ? Font.DemiBold : Font.Normal
                    }
                    Text {
                        anchors.right: parent.right
                        anchors.rightMargin: 12
                        anchors.verticalCenter: parent.verticalCenter
                        text: model.released
                        color: Theme.dim
                        font.pixelSize: 12
                    }
                    MouseArea { id: ma; anchors.fill: parent; hoverEnabled: true; onClicked: dlg.selected = model.vid }
                }
            }
            Text {
                anchors.centerIn: parent
                visible: list.count === 0
                text: Versions.loading ? "Загружаю версии…" : "Версии не найдены"
                color: Theme.dim
                font.pixelSize: 13
            }
        }

        Text { text: "Загрузчик модов"; color: Theme.dim; font.pixelSize: 12 }
        Flow {
            Layout.fillWidth: true
            spacing: 8
            Repeater {
                model: dlg.loaders
                delegate: GChip { text: modelData[1]; checked: dlg.loader === modelData[0]; onClicked: dlg.loader = modelData[0] }
            }
        }
        Text {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            font.pixelSize: 13
            color: Loaders.state === "none" ? Theme.danger : Theme.dim
            text: dlg.loader === "vanilla" ? "Чистый Minecraft без модов."
                : Loaders.state === "checking" ? "Проверяю доступность…"
                : Loaders.state === "ok" ? "Будет установлено: " + Loaders.displayName(dlg.loader) + " " + Loaders.resolved
                : Loaders.state === "none" ? Loaders.displayName(dlg.loader) + " не поддерживает Minecraft " + dlg.selected
                : "Не удалось проверить (нет сети?). Версия подберётся при первом запуске."
        }

        RowLayout {
            Layout.topMargin: 4
            Item { Layout.fillWidth: true }
            GButton { text: "Отмена"; onClicked: dlg.close() }
            GButton {
                text: "Создать"
                primary: true
                enabled: dlg.selected.length > 0 && Loaders.state !== "none" && Loaders.state !== "checking"
                onClicked: {
                    Instances.create(nameField.text, dlg.selected, dlg.loader)
                    dlg.close()
                    dlg.created()
                }
            }
        }
    }
}
