import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Basic
import "./commonUI"
import "./topPage"
import "./bottomPage"
import "./leftMenuPage"
import "./rightMainPage"
import "./basic"
import "./popup/loginPopup"
import "./popup"

WordGameWindow {
    id: window
    width: 800
    height: 600

    Component.onCompleted: {
        authMgr.AutoLoginVerify()
    }

    // top Item
    TopPage {
        id: topItem
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 50
        color: BasicConfig.topPageBgColor
    }

    // left menu Item
    LeftMenuPage {
        id: leftMenuItem
        anchors.left: parent.left
        anchors.top: topItem.bottom
        anchors.bottom: parent.bottom

        property int leftMargin: BasicConfig.leftItemDefLeftMargin             // 菜单栏默认左边距
        anchors.leftMargin: leftMargin

        width: 40
        color: BasicConfig.leftPageBgColor
    }

    // right main Item
    RightMainPage {
        id: rightMainItem
        anchors.left: leftMenuItem.right
        anchors.top: topItem.bottom
        anchors.right: parent.right
        anchors.bottom: bottomShowWordItem.top
        color: BasicConfig.rightPageBgColor
    }

    // bottom show word Item
    BottomPage {
        id: bottomShowWordItem
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 50
        color: BasicConfig.bottomPageBgColor
    }

    Connections {
        target: AppRouter

        function onSig_open_login_popup() {
            loginPopup.open()
        }
    }

    Connections {
        target: httpMgr

        function onSig_http_error(message) {
            AppToast.show(message, BasicConfig.failedColor)
        }
    }

    Connections {
        target: authMgr

        function onSig_auth_test_success(username) {
            AppToast.show("JWT鉴权成功：" + username, BasicConfig.successColor)
        }

        function onSig_auto_login_success(username) {
            BasicConfig.loginSatus = true
            BasicConfig.username = username
        }

        function onSig_logout_success() {
            BasicConfig.loginSatus = false
            BasicConfig.username = ""
            AppToast.show("已退出登录", BasicConfig.successColor)
        }
    }

    // 登录弹窗
    LoginPopup {
        id: loginPopup
        width: 400
        height: 400
        anchors.centerIn: parent
    }

    // 全局提示放到Overlay最上层，避免被登录和词书弹窗遮挡
    Toast {
        id: appToast
        parent: Overlay.overlay
        z: 100000
        duration: 2000
        property int toastMargin: 0

        x: {
            var pos = rightMainItem.mapToItem(Overlay.overlay, rightMainItem.width - width - toastMargin, 0)
            return pos.x
        }
        y: {
            var pos = rightMainItem.mapToItem(Overlay.overlay, 0, rightMainItem.height - height - toastMargin)
            return pos.y
        }
    }

    // 连接全局提示信号
    Connections {
        target: AppToast

        function onSig_show_toast(message, textColor, duration) {
            appToast.show(message, textColor, duration)
        }
    }

}
