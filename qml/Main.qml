import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1080
    height: 680
    minimumWidth: 860
    minimumHeight: 540
    visible: true
    title: "Enka Launcher"
    color: Theme.base

    property int page: StartPage
    property string modsInstance: ""
    readonly property var pageFiles: ["InstancesPage.qml", "ModsPage.qml", "ConsolePage.qml", "ScreenshotsPage.qml", "SettingsPage.qml"]
    readonly property var pageNames: ["Instances", "Mods", "Console", "Screenshots", "Settings"]
    readonly property var pageIcons: ["instances", "mods", "console", "camera", "gear"]

    function toast(text, bad) {
        toastText.text = text
        toastBox.bad = bad === true
        toastAnim.restart()
    }

    MeshBackground { anchors.fill: parent }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 14

        // ---------------- sidebar ----------------
        GlassCard {
            Layout.fillHeight: true
            Layout.preferredWidth: 196

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 6

                RowLayout {
                    Layout.bottomMargin: 18
                    Layout.topMargin: 4
                    spacing: 10
                    Image {
                        width: 42; height: 42
                        sourceSize: Qt.size(84, 84)
                        source: "../assets/cat.png"
                        smooth: true
                        mipmap: true
                    }
                    Column {
                        Text { text: "Enka"; color: Theme.text; font.pixelSize: 21; font.weight: Font.Bold; font.family: Theme.head }
                        Text { text: "Launcher"; color: Theme.dim; font.pixelSize: 11; topPadding: -3 }
                    }
                }

                Repeater {
                    model: win.pageNames
                    delegate: Rectangle {
                        Layout.fillWidth: true
                        height: 42
                        radius: 14
                        readonly property bool sel: win.page === index
                        color: sel ? Qt.rgba(1, 1, 1, 0.11) : (navMa.containsMouse ? Qt.rgba(1, 1, 1, 0.06) : "transparent")
                        border.width: sel ? 1 : 0
                        border.color: Theme.stroke
                        Behavior on color { ColorAnimation { duration: 120 } }

                        Image {
                            x: 14
                            anchors.verticalCenter: parent.verticalCenter
                            width: 20; height: 20
                            sourceSize: Qt.size(40, 40)
                            smooth: true
                            source: "../assets/icons/" + win.pageIcons[index] + ".png"
                            opacity: parent.sel ? 1 : 0.5
                            Behavior on opacity { NumberAnimation { duration: 120 } }
                        }
                        Text {
                            x: 44
                            anchors.verticalCenter: parent.verticalCenter
                            text: modelData
                            font.pixelSize: 14
                            font.weight: parent.sel ? Font.DemiBold : Font.Normal
                            color: parent.sel ? Theme.text : Theme.dim
                        }
                        // running indicator on the Console entry
                        Rectangle {
                            visible: index === 2 && Game.running
                            anchors.right: parent.right
                            anchors.rightMargin: 14
                            anchors.verticalCenter: parent.verticalCenter
                            width: 8; height: 8; radius: 4
                            color: "#5ef2a0"
                        }
                        MouseArea {
                            id: navMa
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: win.page = index
                        }
                    }
                }

                Item { Layout.fillHeight: true }

                // account chip
                Rectangle {
                    Layout.fillWidth: true
                    height: 52
                    radius: 16
                    color: Qt.rgba(1, 1, 1, 0.06)
                    border.width: 1
                    border.color: Theme.stroke
                    Rectangle {
                        x: 10
                        anchors.verticalCenter: parent.verticalCenter
                        width: 32; height: 32; radius: 16
                        color: Qt.rgba(1, 1, 1, 0.1)
                        Image {
                            anchors.centerIn: parent
                            width: 18; height: 18
                            sourceSize: Qt.size(36, 36)
                            smooth: true
                            source: "../assets/icons/users.png"
                        }
                    }
                    Column {
                        x: 50
                        anchors.verticalCenter: parent.verticalCenter
                        width: parent.width - 58
                        Text {
                            width: parent.width
                            text: Config.username.length ? Config.username : "Player"
                            elide: Text.ElideRight
                            color: Theme.text
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                        }
                        Text { text: "Offline account"; color: Theme.dim; font.pixelSize: 11 }
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: win.page = 4
                    }
                }
            }
        }

        // ---------------- content ----------------
        GlassCard {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true

            Loader {
                id: pages
                anchors.fill: parent
                anchors.margins: 26
                anchors.bottomMargin: Game.busy ? 100 : 26
                source: win.pageFiles[win.page]
                Behavior on anchors.bottomMargin { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
                onLoaded: { item.opacity = 0; fade.target = item; fade.restart() }
            }
            NumberAnimation { id: fade; property: "opacity"; from: 0; to: 1; duration: 180 }

            Connections {
                target: pages.item
                ignoreUnknownSignals: true
                function onOpenMods(id) { win.modsInstance = id; win.page = 1 }
                function onOpenConsole() { win.page = 2 }
            }

            // ----- launch / running bar -----
            GlassCard {
                id: bar
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.margins: 14
                height: 70
                radius: 18
                color: Qt.rgba(0.04, 0.04, 0.07, 0.8)
                visible: opacity > 0
                opacity: Game.busy ? 1 : 0
                Behavior on opacity { NumberAnimation { duration: 180 } }

                Column {
                    anchors.left: parent.left
                    anchors.right: stopBtn.left
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.leftMargin: 20
                    anchors.rightMargin: 16
                    spacing: 9
                    Text {
                        width: parent.width
                        elide: Text.ElideRight
                        text: Game.status
                        color: Theme.text
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                    }
                    Rectangle {
                        width: parent.width; height: 6; radius: 3
                        color: Qt.rgba(1, 1, 1, 0.1)
                        Rectangle {
                            height: parent.height; radius: 3
                            width: parent.width * (Game.running ? 1 : Game.progress)
                            color: Game.running ? "#5ef2a0" : Theme.accent
                            Behavior on width { NumberAnimation { duration: 120 } }
                        }
                    }
                }
                GButton {
                    id: stopBtn
                    anchors.right: parent.right
                    anchors.rightMargin: 16
                    anchors.verticalCenter: parent.verticalCenter
                    text: Game.running ? "Kill" : "Cancel"
                    danger: true
                    onClicked: Game.stop()
                }
            }
        }
    }

    // ----- toast -----
    Rectangle {
        id: toastBox
        property bool bad: false
        anchors.horizontalCenter: parent.horizontalCenter
        y: parent.height - height - 26
        z: 100
        width: Math.min(toastText.implicitWidth + 40, parent.width - 60)
        height: 44
        radius: 22
        color: Qt.rgba(0.05, 0.05, 0.08, 0.95)
        border.width: 1
        border.color: bad ? Qt.rgba(1, 0.47, 0.5, 0.6) : Theme.stroke
        opacity: 0
        visible: opacity > 0
        Text {
            id: toastText
            anchors.centerIn: parent
            width: parent.width - 32
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            color: toastBox.bad ? Theme.danger : Theme.text
            font.pixelSize: 13
        }
        SequentialAnimation {
            id: toastAnim
            NumberAnimation { target: toastBox; property: "opacity"; to: 1; duration: 160 }
            PauseAnimation { duration: 3800 }
            NumberAnimation { target: toastBox; property: "opacity"; to: 0; duration: 300 }
        }
    }

    Connections {
        target: Game
        function onFailed(message) { win.toast(message, true); if (win.page !== 2) win.page = 2 }
    }
    Connections {
        target: Mods
        function onMessage(text, isError) { win.toast(text, isError) }
    }
    Connections {
        target: Versions
        function onError(message) { win.toast(message, true) }
    }
}
