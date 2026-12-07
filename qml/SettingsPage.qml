import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: page

    Flickable {
        anchors.fill: parent
        contentWidth: width
        contentHeight: col.implicitHeight + 8
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

        ColumnLayout {
            id: col
            width: parent.width - 10
            spacing: 12

            // ---- java & memory ----
            GlassCard {
                Layout.fillWidth: true
                implicitHeight: jv.implicitHeight + 36
                radius: 20
                ColumnLayout {
                    id: jv
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 10
                    Text { text: "Java и память"; color: Theme.text; font.pixelSize: 16; font.weight: Font.Bold; font.family: Theme.head }
                    GField {
                        Layout.fillWidth: true
                        placeholder: "Путь к Java — пусто: найти или скачать автоматически"
                        text: Config.javaPath
                        onEdited: Config.javaPath = text
                    }
                    RowLayout {
                        Text { text: "Максимум памяти"; color: Theme.dim; font.pixelSize: 13 }
                        Item { Layout.fillWidth: true }
                        Text { text: Config.memoryMb + " МБ"; color: Theme.text; font.pixelSize: 13; font.weight: Font.DemiBold }
                    }
                    GSlider {
                        Layout.fillWidth: true
                        from: 1024; to: 16384; stepSize: 256
                        value: Config.memoryMb
                        onMoved: function (v) { Config.memoryMb = v }
                    }
                }
            }

            // ---- appearance ----
            GlassCard {
                Layout.fillWidth: true
                implicitHeight: ap.implicitHeight + 36
                radius: 20
                ColumnLayout {
                    id: ap
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 12
                    Text { text: "Оформление"; color: Theme.text; font.pixelSize: 16; font.weight: Font.Bold; font.family: Theme.head }
                    Flow {
                        Layout.fillWidth: true
                        spacing: 8
                        Repeater {
                            model: Theme.names
                            delegate: GChip { text: modelData; checked: Config.theme === index; onClicked: Config.theme = index }
                        }
                    }
                    RowLayout {
                        Column {
                            Layout.fillWidth: true
                            Text { text: "Живой фон"; color: Theme.text; font.pixelSize: 14 }
                            Text { text: "Градиент медленно дрейфует. Выключите, чтобы экономить батарею."; color: Theme.dim; font.pixelSize: 12 }
                        }
                        GSwitch { checked: Config.animations; onToggled: function (c) { Config.animations = c } }
                    }
                }
            }

            // ---- downloads & data ----
            GlassCard {
                Layout.fillWidth: true
                implicitHeight: dd.implicitHeight + 36
                radius: 20
                ColumnLayout {
                    id: dd
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 10
                    Text { text: "Загрузки и данные"; color: Theme.text; font.pixelSize: 16; font.weight: Font.Bold; font.family: Theme.head }
                    RowLayout {
                        Text { text: "Параллельных загрузок"; color: Theme.dim; font.pixelSize: 13 }
                        Item { Layout.fillWidth: true }
                        Text { text: Config.maxDownloads; color: Theme.text; font.pixelSize: 13; font.weight: Font.DemiBold }
                    }
                    GSlider {
                        Layout.fillWidth: true
                        from: 1; to: 16; stepSize: 1
                        value: Config.maxDownloads
                        onMoved: function (v) { Config.maxDownloads = v }
                    }
                    RowLayout {
                        Text {
                            Layout.fillWidth: true
                            text: Config.dataDir
                            elide: Text.ElideMiddle
                            color: Theme.dim
                            font.pixelSize: 12
                        }
                        GButton { text: "Открыть папку"; onClicked: Config.openDataDir() }
                    }
                }
            }
        }
    }
}
