import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: page

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            Text {
                text: Game.running ? "Запущено — " + Game.activeName : (Game.busy ? Game.status : "Здесь появится вывод игры")
                color: Theme.dim
                font.pixelSize: 13
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
            GButton { text: "Копировать"; onClicked: { area.selectAll(); area.copy(); area.deselect() } }
            GButton { text: "Очистить"; onClicked: Game.clearLog() }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 16
            color: Qt.rgba(1, 1, 1, 0.035)
            border.width: 1
            border.color: Theme.stroke
            clip: true

            Flickable {
                id: flick
                anchors.fill: parent
                anchors.margins: 6
                contentWidth: width
                contentHeight: area.implicitHeight
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                TextArea {
                    id: area
                    width: flick.width
                    readOnly: true
                    selectByMouse: true
                    wrapMode: TextEdit.Wrap
                    textFormat: TextEdit.PlainText
                    color: "#d8dae6"
                    selectionColor: Theme.accent
                    selectedTextColor: "#0b0b12"
                    font.family: Qt.platform.os === "windows" ? "Consolas" : "monospace"
                    font.pixelSize: 12
                    background: null
                    padding: 10
                    text: Game.log()
                    Component.onCompleted: Qt.callLater(function () { flick.contentY = Math.max(0, flick.contentHeight - flick.height) })
                }
            }
        }
    }

    Connections {
        target: Game
        function onLogChunk(chunk) {
            if (chunk.length === 0) { area.text = ""; return }
            var atBottom = flick.contentY >= flick.contentHeight - flick.height - 40
            area.insert(area.length, chunk)
            if (area.length > 350000) area.remove(0, 100000)
            if (atBottom) Qt.callLater(function () { flick.contentY = Math.max(0, flick.contentHeight - flick.height) })
        }
    }
}
