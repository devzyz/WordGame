import QtQuick 2.15
import QtQuick.Controls
import QtQuick.Controls.Basic
import QtQuick.Layouts
import "../../basic"
import "../../commonUI"
import "./settingChildrenQml"

Item {
    id: settingItem

    function validatePassword(value) {
        if (value.length < 8 || value.length > 15) {
            return "密码长度需要为8~15位"
        }

        if (!/^[a-zA-Z0-9_.@!?]+$/.test(value)) {
            return "密码只能包含字母、数字、_、.、@、!、?"
        }

        var categoryCount = 0
        if (/[a-z]/.test(value)) categoryCount++
        if (/[A-Z]/.test(value)) categoryCount++
        if (/[0-9]/.test(value)) categoryCount++
        if (/[_\.@!\?]/.test(value)) categoryCount++

        if (categoryCount < 2) {
            return "密码至少需要包含两类字符"
        }

        return ""
    }

    function submitChangePassword() {
        var oldPassword = oldPasswordItem.text
        var newPassword = newPasswordItem.text
        var confirmPassword = confirmPasswordItem.text
        var oldPasswordError = validatePassword(oldPassword)
        if (oldPasswordError.length !== 0) {
            AppToast.show(oldPasswordError, BasicConfig.failedColor)
            return
        }

        var newPasswordError = validatePassword(newPassword)
        if (newPasswordError.length !== 0) {
            AppToast.show(newPasswordError, BasicConfig.failedColor)
            return
        }

        if (newPassword !== confirmPassword) {
            AppToast.show("两次输入的密码不一致", BasicConfig.failedColor)
            return
        }

        authMgr.ChangePassword(oldPassword, newPassword, confirmPassword)
    }

    // 顶部的导航栏
    TopMenuItem {
        id: topItem
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 20
        anchors.rightMargin: 20
        height: 40
    }

    Connections {
        target: topItem

        function onJumpYByIndex(index) {
            var targetItem = flickColumn.children[index]
            if (targetItem) {
                flick.contentY = targetItem.y - 5
            }
        }
    }

    Flickable {
        id: flick

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: topItem.bottom
        anchors.bottom: parent.bottom
        anchors.topMargin: 10
        anchors.leftMargin: 20
        anchors.rightMargin: 20

        clip: true
        contentHeight: flickColumn.height

        Behavior on contentY {
            NumberAnimation {
                duration: 200
                easing.type: Easing.InOutQuad
            }
        }

        Column {
            id: flickColumn
            spacing: 16
            width: parent.width

            Item {
                id: profileSection
                width: parent.width
                height: 140

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 24
                    anchors.rightMargin: 24
                    spacing: 28

                    Rectangle {
                        Layout.preferredWidth: 96
                        Layout.preferredHeight: 96
                        radius: 48
                        color: "#F5F5F5"
                        border.color: "#D0D0D0"
                        border.width: 1

                        ShaderImage {
                            anchors.centerIn: parent
                            source: "qrc:/img/topPage/login.png"
                            hoverEnabled: false
                            forceColor: true
                            effectColor: "#222222"
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 18

                        Text {
                            Layout.fillWidth: true
                            text: "用户名：" + (BasicConfig.username.length > 0 ? BasicConfig.username : "未登录")
                            color: "#FFFFFF"
                            font.family: BasicConfig.defaultFont
                            font.pixelSize: 18
                            font.bold: true
                            elide: Text.ElideRight
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 12

                            Text {
                                text: "密码："
                                color: "#FFFFFF"
                                font.family: BasicConfig.defaultFont
                                font.pixelSize: 18
                                font.bold: true
                            }

                            MyButton {
                                Layout.preferredWidth: 96
                                enabled: BasicConfig.loginSatus
                                opacity: enabled ? 1.0 : 0.55
                                btnText: "修改密码"
                                btnDefColor: "#C8E6C9"
                                btnHovColor: "#A5D6A7"
                                btnPressColor: "#81C784"

                                onPress: {
                                    if (!BasicConfig.loginSatus) {
                                        AppToast.show("请先登录", BasicConfig.failedColor)
                                        return
                                    }

                                    changePasswordPopup.open()
                                }
                            }
                        }
                    }
                }
            }

            Item {
                id: systemSection
                width: parent.width
                height: 120

                Column {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.leftMargin: 24
                    anchors.rightMargin: 24
                    spacing: 10

                    Text {
                        width: parent.width
                        text: "系统"
                        color: "#FFFFFF"
                        font.family: BasicConfig.defaultFont
                        font.pixelSize: 18
                        font.bold: true
                    }

                    Text {
                        width: parent.width
                        text: "系统设置后续实现"
                        color: "#B0B0B0"
                        font.family: BasicConfig.defaultFont
                        font.pixelSize: 14
                    }
                }
            }

            Item {
                id: autoWordSlideSection
                width: parent.width
                height: 120

                Column {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.leftMargin: 24
                    anchors.rightMargin: 24
                    spacing: 10

                    Text {
                        width: parent.width
                        text: "自动单词播图"
                        color: "#FFFFFF"
                        font.family: BasicConfig.defaultFont
                        font.pixelSize: 18
                        font.bold: true
                    }

                    Text {
                        width: parent.width
                        text: "自动单词播图设置后续实现"
                        color: "#B0B0B0"
                        font.family: BasicConfig.defaultFont
                        font.pixelSize: 14
                    }
                }
            }

            Item {
                id: shortcutSection
                width: parent.width
                height: 120

                Column {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.leftMargin: 24
                    anchors.rightMargin: 24
                    spacing: 10

                    Text {
                        width: parent.width
                        text: "快捷键"
                        color: "#FFFFFF"
                        font.family: BasicConfig.defaultFont
                        font.pixelSize: 18
                        font.bold: true
                    }

                    Text {
                        width: parent.width
                        text: "快捷键设置后续实现"
                        color: "#B0B0B0"
                        font.family: BasicConfig.defaultFont
                        font.pixelSize: 14
                    }
                }
            }
        }
    }

    Popup {
        id: changePasswordPopup
        width: 440
        height: 320
        modal: true
        focus: true
        closePolicy: Popup.CloseOnEscape
        anchors.centerIn: Overlay.overlay

        onOpened: {
            oldPasswordItem.text = ""
            newPasswordItem.text = ""
            confirmPasswordItem.text = ""
        }

        background: Rectangle {
            radius: 8
            color: BasicConfig.loginPopupBgColor
            border.color: "#3A3D49"
            border.width: 1
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 22
            spacing: 12

            Text {
                Layout.fillWidth: true
                text: "修改密码"
                color: "#FFFFFF"
                font.family: BasicConfig.defaultFont
                font.pixelSize: 20
                font.bold: true
                horizontalAlignment: Text.AlignHCenter
            }

            MyTextField {
                id: oldPasswordItem
                Layout.alignment: Qt.AlignHCenter
                width: 390
                height: 50
                frontText: "原始密码："
                frontVisible: true
                frontTextWidth: 110
                innerBackText: "请输入原始密码"
                textFieldWidth: 240
                pixelSize: 16
                eyeEnable: true
                clearEnable: true
            }

            MyTextField {
                id: newPasswordItem
                Layout.alignment: Qt.AlignHCenter
                width: 390
                height: 50
                frontText: "新密码："
                frontVisible: true
                frontTextWidth: 110
                innerBackText: "请输入新密码"
                textFieldWidth: 240
                pixelSize: 16
                eyeEnable: true
                clearEnable: true
            }

            MyTextField {
                id: confirmPasswordItem
                Layout.alignment: Qt.AlignHCenter
                width: 390
                height: 50
                frontText: "确认密码："
                frontVisible: true
                frontTextWidth: 110
                innerBackText: "请再次输入新密码"
                textFieldWidth: 240
                pixelSize: 16
                eyeEnable: true
                clearEnable: true
            }

            RowLayout {
                Layout.alignment: Qt.AlignRight
                spacing: 10

                MyButton {
                    Layout.preferredWidth: 78
                    btnText: "取消"

                    onPress: {
                        changePasswordPopup.close()
                    }
                }

                MyButton {
                    Layout.preferredWidth: 78
                    btnText: "确认"
                    btnDefColor: "#C8E6C9"
                    btnHovColor: "#A5D6A7"
                    btnPressColor: "#81C784"

                    onPress: {
                        settingItem.submitChangePassword()
                    }
                }
            }
        }
    }

    Connections {
        target: authMgr

        function onSig_change_password_success() {
            changePasswordPopup.close()
            AppToast.show("密码修改成功", BasicConfig.successColor)
        }
    }
}
