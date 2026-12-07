import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: page
    property string offlineError: ""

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

            // ---- account list ----
            Repeater {
                model: Accounts
                delegate: Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 64
                    radius: 18
                    color: Qt.rgba(1, 1, 1, model.active ? 0.09 : 0.045)
                    border.width: 1
                    border.color: model.active ? Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.7) : Theme.stroke

                    SkinHead {
                        id: head
                        x: 12
                        anchors.verticalCenter: parent.verticalCenter
                        width: 40; height: 40
                        skin: model.skin
                        letter: model.name.length ? model.name.charAt(0).toUpperCase() : "?"
                    }
                    Column {
                        anchors.left: head.right
                        anchors.leftMargin: 14
                        anchors.right: actions.left
                        anchors.rightMargin: 10
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 3
                        Text { width: parent.width; elide: Text.ElideRight; text: model.name; color: Theme.text; font.pixelSize: 15; font.weight: Font.DemiBold }
                        Text {
                            text: model.type === "microsoft" ? "Microsoft · лицензия" : "Офлайн"
                            color: model.type === "microsoft" ? Theme.accent : Theme.dim
                            font.pixelSize: 12
                        }
                    }
                    Row {
                        id: actions
                        anchors.right: parent.right
                        anchors.rightMargin: 12
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 8
                        Text {
                            visible: model.active
                            anchors.verticalCenter: parent.verticalCenter
                            text: "Используется"
                            color: Theme.accent
                            font.pixelSize: 12
                            font.weight: Font.DemiBold
                        }
                        GButton { visible: !model.active; implicitHeight: 32; padding: 14; text: "Выбрать"; onClicked: Accounts.setActive(model.aid) }
                        GButton { visible: Accounts.rowCount() > 1; implicitHeight: 32; padding: 14; text: "Удалить"; danger: true; onClicked: Accounts.remove(model.aid) }
                    }
                }
            }

            // ---- Microsoft sign-in ----
            GlassCard {
                Layout.fillWidth: true
                implicitHeight: ms.implicitHeight + 36
                radius: 20
                ColumnLayout {
                    id: ms
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 10
                    Text { text: "Официальный аккаунт Microsoft"; color: Theme.text; font.pixelSize: 16; font.weight: Font.Bold; font.family: Theme.head }

                    GButton {
                        visible: Accounts.loginState === "idle"
                        text: "Войти через Microsoft"
                        primary: true
                        onClicked: Accounts.startLogin()
                    }

                    // device-code step
                    ColumnLayout {
                        visible: Accounts.loginState === "code"
                        Layout.fillWidth: true
                        spacing: 10
                        Text {
                            Layout.fillWidth: true
                            wrapMode: Text.Wrap
                            text: "Откройте страницу Microsoft и введите код:"
                            color: Theme.dim
                            font.pixelSize: 13
                        }
                        RowLayout {
                            spacing: 14
                            Rectangle {
                                implicitWidth: codeText.implicitWidth + 40
                                implicitHeight: 54
                                radius: 16
                                color: Qt.rgba(0, 0, 0, 0.4)
                                border.width: 1
                                border.color: Theme.stroke
                                Text {
                                    id: codeText
                                    anchors.centerIn: parent
                                    text: Accounts.userCode
                                    color: Theme.accent
                                    font.pixelSize: 26
                                    font.family: Theme.head
                                    font.weight: Font.Bold
                                    font.letterSpacing: 3
                                }
                            }
                            GButton { text: "Открыть страницу"; primary: true; onClicked: Accounts.openVerifyPage() }
                            GButton { text: "Отмена"; onClicked: Accounts.cancelLogin() }
                        }
                        Text { text: Accounts.verifyUrl; color: Theme.dim; font.pixelSize: 12 }
                        Text { text: "Жду подтверждения…"; color: Theme.dim; font.pixelSize: 12 }
                    }
                    Text {
                        visible: Accounts.loginState === "working"
                        text: "Входим в аккаунт…"
                        color: Theme.dim
                        font.pixelSize: 13
                    }
                    Text {
                        visible: Accounts.loginError.length > 0
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        text: Accounts.loginError
                        color: Theme.danger
                        font.pixelSize: 13
                    }

                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.stroke; Layout.topMargin: 4 }
                    Text {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        color: Theme.dim
                        font.pixelSize: 12
                        lineHeight: 1.15
                        text: "Для входа нужен Application (client) ID вашего Azure-приложения, одобренного Mojang " +
                              "(aka.ms/AppRegInfo). В Azure: Authentication → Allow public client flows = Yes, " +
                              "аккаунты — «Personal Microsoft accounts»."
                    }
                    GField {
                        Layout.fillWidth: true
                        placeholder: "Application (client) ID, например 12345678-abcd-…"
                        text: Accounts.clientId
                        onEdited: Accounts.clientId = text
                    }
                }
            }

            // ---- offline ----
            GlassCard {
                Layout.fillWidth: true
                implicitHeight: off.implicitHeight + 36
                radius: 20
                ColumnLayout {
                    id: off
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 10
                    Text { text: "Офлайн-аккаунт"; color: Theme.text; font.pixelSize: 16; font.weight: Font.Bold; font.family: Theme.head }
                    Text {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        text: "Только ник, без лицензии: подходит для одиночной игры и серверов без проверки аккаунта."
                        color: Theme.dim
                        font.pixelSize: 12
                    }
                    RowLayout {
                        spacing: 8
                        GField { id: offName; Layout.fillWidth: true; placeholder: "Ник (3–16 символов)"; maximumLength: 16; onAccepted: addBtn.clicked() }
                        GButton {
                            id: addBtn
                            text: "Добавить"
                            onClicked: { page.offlineError = Accounts.addOffline(offName.text); if (page.offlineError === "") offName.text = "" }
                        }
                    }
                    Text { visible: page.offlineError.length > 0; text: page.offlineError; color: Theme.danger; font.pixelSize: 12 }
                }
            }
        }
    }
}
