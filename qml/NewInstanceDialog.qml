import QtQuick
import QtQuick.Layouts

GDialog {
    id: dlg
    dialogWidth: 560
    property string selected: ""
    property string loader: "vanilla"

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

        Text { text: "New instance"; color: Theme.text; font.pixelSize: 21; font.weight: Font.DemiBold; font.family: Theme.head }

        GField {
            id: nameField
            Layout.fillWidth: true
            placeholder: "Name (optional)"
        }

        RowLayout {
            spacing: 8
            GChip { text: "Release"; checked: Versions.filter === "release"; onClicked: Versions.filter = "release" }
            GChip { text: "Snapshot"; checked: Versions.filter === "snapshot"; onClicked: Versions.filter = "snapshot" }
            GChip { text: "Old"; checked: Versions.filter === "old"; onClicked: Versions.filter = "old" }
            Item { Layout.fillWidth: true }
            GField {
                id: searchField
                Layout.preferredWidth: 170
                implicitHeight: 32
                radius: 16
                placeholder: "Search…"
                onEdited: Versions.search = text
            }
        }

        // version list
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 230
            radius: 14
            color: Qt.rgba(0, 0, 0, 0.25)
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
                    height: 36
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
                    MouseArea {
                        id: ma
                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: dlg.selected = model.vid
                    }
                }
            }
            Text {
                anchors.centerIn: parent
                visible: list.count === 0
                text: Versions.loading ? "Loading versions…" : "No versions found"
                color: Theme.dim
                font.pixelSize: 13
            }
        }

        RowLayout {
            spacing: 8
            Text { text: "Loader"; color: Theme.dim; font.pixelSize: 13; Layout.rightMargin: 6 }
            GChip { text: "Vanilla"; checked: dlg.loader === "vanilla"; onClicked: dlg.loader = "vanilla" }
            GChip { text: "Fabric"; checked: dlg.loader === "fabric"; onClicked: dlg.loader = "fabric" }
            Item { Layout.fillWidth: true }
            GButton { text: "Cancel"; onClicked: dlg.close() }
            GButton {
                text: "Create"
                primary: true
                enabled: dlg.selected.length > 0
                onClicked: {
                    Instances.create(nameField.text, dlg.selected, dlg.loader)
                    dlg.close()
                }
            }
        }
    }
}
