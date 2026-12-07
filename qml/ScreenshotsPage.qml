import QtQuick
import QtQuick.Layouts

Item {
    id: page
    property string inst: Instances.topId()
    property var shots: []

    function refresh() { shots = inst.length ? Instances.screenshots(inst) : [] }
    Component.onCompleted: refresh()
    onInstChanged: refresh()

    ColumnLayout {
        anchors.fill: parent
        spacing: 16

        RowLayout {
            Layout.fillWidth: true
            Column {
                Text { text: "Screenshots"; color: Theme.text; font.pixelSize: 28; font.weight: Font.Bold; font.family: Theme.head }
                Text {
                    text: page.shots.length === 0 ? "F2 in game saves a screenshot here" : page.shots.length + " screenshots"
                    color: Theme.dim
                    font.pixelSize: 13
                }
            }
            Item { Layout.fillWidth: true }
            GButton { text: "Refresh"; onClicked: page.refresh() }
            GButton { text: "Open folder"; icon: "camera"; enabled: page.inst.length > 0; onClicked: Instances.openScreenshotsFolder(page.inst) }
        }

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
                        text: model.name
                        checked: model.iid === page.inst
                        onClicked: page.inst = model.iid
                    }
                }
            }
        }

        GridView {
            id: grid
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: page.shots
            readonly property int cols: Math.max(1, Math.floor(width / 250))
            cellWidth: Math.floor(width / cols)
            cellHeight: Math.round(cellWidth * 0.62) + 8
            boundsBehavior: Flickable.StopAtBounds
            cacheBuffer: 600

            delegate: Item {
                width: grid.cellWidth
                height: grid.cellHeight
                Rectangle {
                    anchors.fill: parent
                    anchors.margins: 5
                    radius: 14
                    color: Qt.rgba(1, 1, 1, 0.05)
                    border.width: 1
                    border.color: ma.containsMouse ? Theme.accent : Theme.stroke
                    clip: true
                    Image {
                        anchors.fill: parent
                        anchors.margins: 1
                        source: modelData.url
                        asynchronous: true
                        sourceSize.width: 420
                        fillMode: Image.PreserveAspectCrop
                        smooth: true
                    }
                    MouseArea {
                        id: ma
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: Instances.openPath(modelData.file)
                    }
                }
            }

            Text {
                anchors.centerIn: parent
                visible: grid.count === 0
                text: Instances.count === 0 ? "Create an instance first" : "No screenshots yet"
                color: Theme.dim
                font.pixelSize: 14
            }
        }
    }
}
