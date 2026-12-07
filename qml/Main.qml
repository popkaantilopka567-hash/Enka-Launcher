import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 800
    height: 540
    minimumWidth: 680
    minimumHeight: 460
    visible: true
    title: "Enka Launcher"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint

    // 0 home, 1 mods, 2 console, 3 screenshots, 4 settings, 5 accounts
    property int page: StartPage
    property string modsInstance: ""
    readonly property var pageFiles: ["InstancesPage.qml", "ModsPage.qml", "ConsolePage.qml",
                                      "ScreenshotsPage.qml", "SettingsPage.qml", "AccountsPage.qml"]
    readonly property var pageTitles: ["Enka Launcher", "Моды", "Консоль", "Скриншоты", "Настройки", "Аккаунты"]
    readonly property var nav: [
        {icon: "caret-right", page: 0, tip: "Сборки"},
        {icon: "calendar-add", page: -1, tip: "Новая сборка"},
        {icon: "camera", page: 3, tip: "Скриншоты"},
        {icon: "users", page: 5, tip: "Аккаунты"},
        {icon: "gear", page: 4, tip: "Настройки"}
    ]

    function toast(text, bad) {
        toastText.text = text
        toastBox.bad = bad === true
        toastAnim.restart()
    }

    Rectangle {
        id: frame
        anchors.fill: parent
        radius: 30
        color: Theme.frame

        // ------------------------------------------------------------ sidebar
        Column {
            id: sidebar
            x: 0
            y: 96
            width: 62
            spacing: 26
            Repeater {
                model: win.nav
                delegate: Item {
                    id: navItem
                    width: 62
                    height: 44
                    readonly property bool sel: modelData.page === win.page ||
                                                (modelData.page === 0 && (win.page === 1 || win.page === 2))
                    Image {
                        anchors.centerIn: parent
                        width: 120; height: 120
                        source: "../assets/glow.png"
                        opacity: navItem.sel ? 1 : 0
                        Behavior on opacity { NumberAnimation { duration: 200 } }
                    }
                    Image {
                        id: ico
                        anchors.centerIn: parent
                        width: 30; height: 30
                        sourceSize: Qt.size(60, 60)
                        smooth: true
                        source: "../assets/icons/" + modelData.icon + ".png"
                        opacity: navItem.sel ? 1 : (ma.containsMouse ? 0.8 : 0.42)
                        scale: ma.pressed ? 0.92 : 1
                        Behavior on opacity { NumberAnimation { duration: 140 } }
                        Behavior on scale { NumberAnimation { duration: 90 } }
                    }
                    MouseArea {
                        id: ma
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: modelData.page < 0 ? newDialog.open() : win.page = modelData.page
                    }
                    ToolTip.visible: ma.containsMouse
                    ToolTip.delay: 500
                    ToolTip.text: modelData.tip
                }
            }
        }

        // ------------------------------------------------------------ content
        Item {
            id: content
            x: 62
            y: 10
            width: parent.width - 72
            height: parent.height - 18

            RoundedImage {
                anchors.fill: parent
                radius: 26
                source: "../assets/bg2.jpg"
            }

            // ---- header (also the window drag area)
            Item {
                id: header
                x: 30
                y: 14
                width: parent.width - 60
                height: 92
                DragHandler {
                    target: null
                    grabPermissions: PointerHandler.CanTakeOverFromAnything
                    onActiveChanged: if (active) win.startSystemMove()
                }

                Row {
                    id: line1
                    spacing: 12
                    Text {
                        id: hello
                        text: win.page === 0 ? "Приветушки!" : "Enka Launcher"
                        color: Theme.text
                        font.pixelSize: 30
                        font.family: Theme.head
                        font.weight: Font.Bold
                    }
                    Text {
                        anchors.baseline: hello.baseline
                        text: win.page === 0 ? "Часов в игре: " + Instances.totalText
                            : win.page === 5 ? "Сейчас: " + Accounts.activeName : ""
                        color: Theme.dim
                        font.pixelSize: 14
                        font.family: Theme.head
                        font.weight: Font.Bold
                    }
                }
                GradientText {
                    y: 38
                    text: win.page === 0 ? "Enka Launcher" : win.pageTitles[win.page]
                    pixelSize: 40
                }
            }

            // ---- cat + window buttons (top right)
            Row {
                id: topRight
                anchors.right: parent.right
                anchors.rightMargin: 22
                y: 16
                spacing: 8
                Row {
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 6
                    Rectangle {
                        width: 26; height: 26; radius: 13
                        color: minMa.containsMouse ? Qt.rgba(1, 1, 1, 0.18) : Qt.rgba(1, 1, 1, 0.07)
                        Rectangle { anchors.centerIn: parent; width: 10; height: 2; radius: 1; color: Theme.text }
                        MouseArea { id: minMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: win.showMinimized() }
                    }
                    Rectangle {
                        width: 26; height: 26; radius: 13
                        color: closeMa.containsMouse ? Qt.rgba(1, 0.4, 0.45, 0.55) : Qt.rgba(1, 1, 1, 0.07)
                        Rectangle { anchors.centerIn: parent; width: 11; height: 2; radius: 1; rotation: 45; color: Theme.text }
                        Rectangle { anchors.centerIn: parent; width: 11; height: 2; radius: 1; rotation: -45; color: Theme.text }
                        MouseArea { id: closeMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: win.close() }
                    }
                }
                Image {
                    width: 38; height: 38
                    sourceSize: Qt.size(76, 76)
                    smooth: true
                    source: "../assets/cat-pink.png"
                }
            }

            // ------------------------------------------------------------ list panel
            Rectangle {
                id: listPanel
                x: 22
                y: 108
                width: parent.width - 44
                height: parent.height - 108 - 16
                radius: 28
                color: Theme.panel

                Loader {
                    id: pages
                    anchors.fill: parent
                    anchors.margins: 20
                    anchors.bottomMargin: Game.busy ? 92 : 20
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
                Rectangle {
                    id: bar
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    anchors.margins: 14
                    height: 66
                    radius: 20
                    color: Qt.rgba(1, 1, 1, 0.07)
                    border.width: 1
                    border.color: Theme.stroke
                    visible: opacity > 0
                    opacity: Game.busy ? 1 : 0
                    Behavior on opacity { NumberAnimation { duration: 180 } }

                    Column {
                        anchors.left: parent.left
                        anchors.right: btns.left
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.leftMargin: 20
                        anchors.rightMargin: 14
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
                    Row {
                        id: btns
                        anchors.right: parent.right
                        anchors.rightMargin: 14
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 8
                        GButton { text: "Лог"; visible: win.page !== 2; onClicked: win.page = 2 }
                        GButton { text: Game.running ? "Закрыть игру" : "Отмена"; danger: true; onClicked: Game.stop() }
                    }
                }
            }
        }

        // ------------------------------------------------------------ toast
        Rectangle {
            id: toastBox
            property bool bad: false
            anchors.horizontalCenter: parent.horizontalCenter
            y: parent.height - height - 28
            z: 100
            width: Math.min(toastText.implicitWidth + 40, parent.width - 90)
            height: 44
            radius: 22
            color: Qt.rgba(0.05, 0.05, 0.08, 0.96)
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
                PauseAnimation { duration: 4200 }
                NumberAnimation { target: toastBox; property: "opacity"; to: 0; duration: 300 }
            }
        }

        // ------------------------------------------------------------ resize handles (frameless window)
        component Edge: MouseArea {
            property int edges
            hoverEnabled: true
            z: 200
            onPressed: win.startSystemResize(edges)
        }
        Edge { edges: Qt.LeftEdge;   cursorShape: Qt.SizeHorCursor; x: 0; y: 14; width: 5; height: parent.height - 28 }
        Edge { edges: Qt.RightEdge;  cursorShape: Qt.SizeHorCursor; x: parent.width - 5; y: 14; width: 5; height: parent.height - 28 }
        Edge { edges: Qt.TopEdge;    cursorShape: Qt.SizeVerCursor; x: 14; y: 0; width: parent.width - 28; height: 5 }
        Edge { edges: Qt.BottomEdge; cursorShape: Qt.SizeVerCursor; x: 14; y: parent.height - 5; width: parent.width - 28; height: 5 }
        Edge { edges: Qt.LeftEdge | Qt.TopEdge;     cursorShape: Qt.SizeFDiagCursor; x: 0; y: 0; width: 14; height: 14 }
        Edge { edges: Qt.RightEdge | Qt.BottomEdge; cursorShape: Qt.SizeFDiagCursor; x: parent.width - 14; y: parent.height - 14; width: 14; height: 14 }
        Edge { edges: Qt.RightEdge | Qt.TopEdge;    cursorShape: Qt.SizeBDiagCursor; x: parent.width - 14; y: 0; width: 14; height: 14 }
        Edge { edges: Qt.LeftEdge | Qt.BottomEdge;  cursorShape: Qt.SizeBDiagCursor; x: 0; y: parent.height - 14; width: 14; height: 14 }
    }

    NewInstanceDialog { id: newDialog; onCreated: win.page = 0 }
    Component.onCompleted: if (StartPage === 6) { page = 0; newDialog.open() } // dev: --page 6 previews the dialog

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
