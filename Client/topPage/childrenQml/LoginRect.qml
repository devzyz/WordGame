import QtQuick 2.15
import QtQuick.Controls
import "../../basic"
import "../../commonUI"

Rectangle {
    id: root

    /*
     * openUserMenu打开已登录用户菜单
     */
    function openUserMenu() {
        var pos = root.mapToItem(Overlay.overlay, 0, root.height)
        userMenuPopup.x = Math.max(8, pos.x + root.width - userMenuPopup.width)
        userMenuPopup.y = pos.y + 6
        userMenuPopup.open()
    }

    Row {
        anchors.centerIn: parent
        spacing: 10

        // 登录图片
        Rectangle {
            id: loginImgRect
            border.width: 1
            border.color: BasicConfig.topImgDefaultColor
            height: 24
            width: 24
            radius: height / 2
            color: "transparent"
            anchors.verticalCenter: parent.verticalCenter

            ShaderImage {
                source: "qrc:/img/topPage/login.png"
                anchors.centerIn: parent
                hoverEnabled: false
            }
        }

        // 登录状态
        Rectangle {
            id: loginStatusRect
            height: 15
            width: 35
            radius: 5
            border.width: 1
            border.color: BasicConfig.loginSatus ? BasicConfig.successColor : BasicConfig.topImgDefaultColor
            color: BasicConfig.loginSatus ? BasicConfig.successColor : "transparent"
            anchors.verticalCenter: parent.verticalCenter

            Text {
                anchors.centerIn: parent
                text: BasicConfig.loginSatus ? "已登录" : "未登录"
                font.bold: true
                font.pixelSize: 8
                font.family: BasicConfig.defaultFont
                color: BasicConfig.loginSatus ? "white" : BasicConfig.topImgDefaultColor
            }
        }
    }

    // 背景高亮
    Rectangle {
        id: bgRect
        anchors.centerIn: parent
        height: parent.height / 3 * 2
        width: parent.width
        radius: height * 2 / 3
        color: "transparent"

        Behavior on color {
            ColorAnimation {
                duration: 150
                easing.type: Easing.InOutQuad
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: containsMouse ? Qt.PointingHandCursor : Qt.ArrowCursor

        onEntered: {
            bgRect.color = "#1AFFFFFF"
        }

        onExited: {
            bgRect.color = "transparent"
        }

        onClicked: {
            if (!BasicConfig.loginSatus) {
                AppRouter.openLoginPopup()
            } else {
                root.openUserMenu()
            }
        }
    }

    Popup {
        id: userMenuPopup
        parent: Overlay.overlay
        width: 190
        height: 150
        modal: false
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        background: Rectangle {
            color: "#FFFFFF"
            radius: 8
            border.color: "#E0E0E0"
            border.width: 1
        }

        contentItem: Column {
            anchors.fill: parent
            anchors.margins: 14
            spacing: 12

            Row {
                width: parent.width
                height: 50
                spacing: 10

                Rectangle {
                    width: 42
                    height: 42
                    radius: 21
                    color: "#F1F5F9"
                    border.width: 1
                    border.color: "#D9E2EC"
                    anchors.verticalCenter: parent.verticalCenter

                    ShaderImage {
                        source: "qrc:/img/topPage/login.png"
                        anchors.centerIn: parent
                        hoverEnabled: false
                        forceColor: true
                        effectColor: BasicConfig.successColor
                    }
                }

                Label {
                    width: parent.width - 52
                    anchors.verticalCenter: parent.verticalCenter
                    text: BasicConfig.username
                    color: "#333333"
                    font.family: BasicConfig.defaultFont
                    font.pixelSize: 15
                    font.bold: true
                    elide: Text.ElideRight
                }
            }

            MyBottom {
                width: parent.width
                height: 34
                radius: 6
                color: "#F56C6C"
                labelText: "退出登录"
                labelColor: "#FFFFFF"
                pixelSize: 13

                onClicked: {
                    userMenuPopup.close()
                    authMgr.Logout()
                }
            }
        }
    }
}
