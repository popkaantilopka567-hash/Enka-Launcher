import QtQuick
import QtQuick.Layouts

Item {
    id: page
    property string inst: win.modsInstance
    property bool browse: true
    property var installedList: []

    function refreshInstalled() { installedList = Mods.installed(inst) }
    function runSearch() { if (inst.length) Mods.search(searchField.text, inst) }

    Component.onCompleted: {
        // default to the first instance in the list
        if (inst.length === 0)
            inst = Instances.firstId()
        refreshInstalled()
        if (browse) runSearch()
    }
    onInstChanged: { refreshInstalled(); if (browse) runSearch() }

    Connections { target: Mods; function onInstalledChanged() { page.refreshInstalled() } }

    ColumnLayout {
        anchors.fill: parent
        spacing: 16

        RowLayout {
            Layout.fillWidth: true
            Column {
                Text { text: "Mods"; color: Theme.text; font.pixelSize: 28; font.weight: Font.Bold; font.family: Theme.head }
                Text { text: "Modrinth · Fabric"; color: Theme.dim; font.pixelSize: 13 }
            }
            Item { Layout.fillWidth: true }
            GButton { text: "Open mods folder"; enabled: page.inst.length > 0; onClicked: Mods.openFolder(page.inst) }
        }

        // instance picker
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
                        text: model.name + "  ·  " + model.version + (model.loader === "fabric" ? "" : "  (vanilla)")
                        checked: model.iid === page.inst
                        onClicked: page.inst = model.iid
                    }
                }
            }
        }

        RowLayout {
            spacing: 8
            GChip { text: "Browse"; checked: page.browse; onClicked: { page.browse = true; page.runSearch() } }
            GChip { text: "Installed (" + page.installedList.length + ")"; checked: !page.browse; onClicked: { page.browse = false; page.refreshInstalled() } }
            Item { Layout.fillWidth: true }
            GField {
                id: searchField
                visible: page.browse
                Layout.preferredWidth: 260
                implicitHeight: 34
                radius: 17
                placeholder: "Search mods…  (Enter)"
                onAccepted: page.runSearch()
            }
        }

        // ---- browse ----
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
                height: 76
                radius: 16
                color: Qt.rgba(1, 1, 1, rowMa.containsMouse ? 0.07 : 0.04)
                border.width: 1
                border.color: Theme.stroke
                MouseArea { id: rowMa; anchors.fill: parent; hoverEnabled: true }

                Rectangle {
                    id: iconBox
                    x: 12; y: 12
                    width: 52; height: 52; radius: 13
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
                        text: model.title + "  "
                        color: Theme.text
                        font.pixelSize: 15
                        font.weight: Font.DemiBold
                        Text {
                            anchors.left: parent.left
                            anchors.leftMargin: parent.contentWidth
                            text: "by " + model.author + "  ·  " + (model.downloads >= 1000000 ? (model.downloads / 1000000).toFixed(1) + "M" : model.downloads >= 1000 ? Math.round(model.downloads / 1000) + "k" : model.downloads) + " downloads"
                            color: Theme.dim
                            font.pixelSize: 12
                            font.weight: Font.Normal
                        }
                    }
                    Text {
                        width: parent.width
                        elide: Text.ElideRight
                        maximumLineCount: 2
                        wrapMode: Text.Wrap
                        text: model.desc
                        color: Theme.dim
                        font.pixelSize: 13
                    }
                }
                GButton {
                    id: installBtn
                    anchors.right: parent.right
                    anchors.rightMargin: 14
                    anchors.verticalCenter: parent.verticalCenter
                    text: Mods.installing ? "…" : "Install"
                    primary: true
                    enabled: !Mods.installing
                    onClicked: Mods.install(model.pid, page.inst)
                }
            }

            Text {
                anchors.centerIn: parent
                visible: results.count === 0
                text: Instances.count === 0 ? "Create an instance first"
                    : Mods.loading ? "Searching…" : "No results"
                color: Theme.dim
                font.pixelSize: 14
            }
        }

        // ---- installed ----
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
                radius: 14
                color: Qt.rgba(1, 1, 1, 0.04)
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
                    text: "Remove"
                    danger: true
                    padding: 14
                    onClicked: Mods.remove(page.inst, modelData.file)
                }
            }
            Text {
                anchors.centerIn: parent
                visible: installedView.count === 0
                text: "No mods installed"
                color: Theme.dim
                font.pixelSize: 14
            }
        }
    }
}
