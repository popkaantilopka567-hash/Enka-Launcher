import QtQuick
import QtQuick.Controls.Basic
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
            width: parent.width - 12
            spacing: 14

            Text { text: "Settings"; color: Theme.text; font.pixelSize: 28; font.weight: Font.Bold; font.family: Theme.head; Layout.bottomMargin: 4 }

            // ---- account ----
            GlassCard {
                Layout.fillWidth: true
                implicitHeight: acc.implicitHeight + 36
                radius: 18
                ColumnLayout {
                    id: acc
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 10
                    Text { text: "Offline account"; color: Theme.text; font.pixelSize: 15; font.weight: Font.DemiBold; font.family: Theme.head }
                    GField {
                        Layout.fillWidth: true
                        placeholder: "Player name"
                        text: Config.username
                        maximumLength: 16
                        onEdited: Config.username = text
                    }
                    Text {
                        text: "UUID  " + Config.uuid
                        color: Theme.dim
                        font.pixelSize: 12
                        font.family: Qt.platform.os === "windows" ? "Consolas" : "monospace"
                    }
                }
            }

            // ---- java & memory ----
            GlassCard {
                Layout.fillWidth: true
                implicitHeight: jv.implicitHeight + 36
                radius: 18
                ColumnLayout {
                    id: jv
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 10
                    Text { text: "Java & memory"; color: Theme.text; font.pixelSize: 15; font.weight: Font.DemiBold; font.family: Theme.head }
                    GField {
                        Layout.fillWidth: true
                        placeholder: "Java path — leave empty to auto-detect / download"
                        text: Config.javaPath
                        onEdited: Config.javaPath = text
                    }
                    RowLayout {
                        Text { text: "Max memory"; color: Theme.dim; font.pixelSize: 13 }
                        Item { Layout.fillWidth: true }
                        Text { text: Config.memoryMb + " MB"; color: Theme.text; font.pixelSize: 13; font.weight: Font.DemiBold }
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
                radius: 18
                ColumnLayout {
                    id: ap
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 12
                    Text { text: "Appearance"; color: Theme.text; font.pixelSize: 15; font.weight: Font.DemiBold; font.family: Theme.head }
                    Flow {
                        Layout.fillWidth: true
                        spacing: 10
                        Repeater {
                            model: Theme.names
                            delegate: Rectangle {
                                id: card
                                readonly property int themeIdx: index
                                width: 118; height: 64; radius: 16
                                readonly property bool sel: Config.theme === index
                                color: Qt.rgba(1, 1, 1, 0.05)
                                border.width: sel ? 2 : 1
                                border.color: sel ? Theme.accent : Theme.stroke
                                Row {
                                    x: 12; y: 12
                                    spacing: -8
                                    Repeater {
                                        model: 3
                                        delegate: Rectangle {
                                            width: 22; height: 22; radius: 11
                                            color: Theme.swatch(card.themeIdx, index)
                                            border.width: 2
                                            border.color: Qt.rgba(0.06, 0.06, 0.1, 1)
                                        }
                                    }
                                }
                                Text {
                                    x: 12
                                    anchors.bottom: parent.bottom
                                    anchors.bottomMargin: 10
                                    text: modelData
                                    color: Theme.text
                                    font.pixelSize: 13
                                    font.weight: parent.sel ? Font.DemiBold : Font.Normal
                                }
                                MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: Config.theme = index }
                            }
                        }
                    }
                    RowLayout {
                        Column {
                            Layout.fillWidth: true
                            Text { text: "Background image"; color: Theme.text; font.pixelSize: 14 }
                            Text { text: "Dark mesh photo under the live gradient."; color: Theme.dim; font.pixelSize: 12 }
                        }
                        GSwitch { checked: Config.bgImage; onToggled: function (c) { Config.bgImage = c } }
                    }
                    RowLayout {
                        Column {
                            Layout.fillWidth: true
                            Text { text: "Animated background"; color: Theme.text; font.pixelSize: 14 }
                            Text { text: "Turn off to save battery; the gradient stays static."; color: Theme.dim; font.pixelSize: 12 }
                        }
                        GSwitch { checked: Config.animations; onToggled: function (c) { Config.animations = c } }
                    }
                }
            }

            // ---- downloads & data ----
            GlassCard {
                Layout.fillWidth: true
                implicitHeight: dd.implicitHeight + 36
                radius: 18
                ColumnLayout {
                    id: dd
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 10
                    Text { text: "Downloads & data"; color: Theme.text; font.pixelSize: 15; font.weight: Font.DemiBold; font.family: Theme.head }
                    RowLayout {
                        Text { text: "Parallel downloads"; color: Theme.dim; font.pixelSize: 13 }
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
                        GButton { text: "Open folder"; onClicked: Config.openDataDir() }
                    }
                }
            }
        }
    }
}
