import QtQuick 2.15
import QtQuick.Controls
import "../../basic"
import "../../commonUI"

Popup {
    id: registerPopup

    signal sig_register_http_req(string username, string password)

    width: 400
    height: 360
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape
    anchors.centerIn: Overlay.overlay

    // 背景圆角
    background: Rectangle {
        anchors.fill: parent
        radius: 10
        color: BasicConfig.loginPopupBgColor
    }

    // 提示注册错误信息
    function showRegisterFailed(message) {
        AppToast.show(message, BasicConfig.failedColor)
    }

    // 清空文本
    function clearForm() {
        usernameItem.text = ""
        passwordItem.text = ""
        confirmPasswordItem.text = ""
    }

    function submit() {
        var username = usernameItem.text.trim()
        var password = passwordItem.text
        var confirmPassword = confirmPasswordItem.text
        // 用户名校验
        // value为参数，返回值为字符串
        // 字符串为空标识校验成功，否则标识校验失败，返回的是对应的失败信息
        var validateUsername = (value) => {
            if (value.length === 0) {
                return "请输入用户名"
            }

            if (value.length > 30) {
                return "用户名长度不能超过30位"
            }

            if (!/^[\u4e00-\u9fa5a-zA-Z_]+$/.test(value)) {
                return "用户名只能包含中文、英文、下划线"
            }

            return ""
        }
        // 密码校验
        var validatePassword = (value) => {
            if (value.length < 8 || value.length > 15) {
                return "密码长度需要为8~15位"
            }

            if (!/^[a-zA-Z0-9_.@!?]+$/.test(value)) {
                return "密码只能包含字母、数字、_、.、@、!、?"
            }

            // 密码类型数量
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
        // 确认密码校验
        var validateConfirmPassword = (value) => {
            if (value.length < 8 || value.length > 15) {
                return "确认密码长度需要为8~15位"
            }

            if (!/^[a-zA-Z0-9_.@!?]+$/.test(value)) {
                return "确认密码只能包含字母、数字、_、.、@、!、?"
            }

            // 密码类型数量
            var categoryCount = 0
            if (/[a-z]/.test(value)) categoryCount++
            if (/[A-Z]/.test(value)) categoryCount++
            if (/[0-9]/.test(value)) categoryCount++
            if (/[_\.@!\?]/.test(value)) categoryCount++

            if (categoryCount < 2) {
                return "确认密码至少需要包含两类字符"
            }

            return ""
        }

        // 校验用户名
        var usernameError = validateUsername(username)
        if (usernameError.length !== 0) {
            showRegisterFailed(usernameError)
            return
        }

        // 校验密码
        var passwordError = validatePassword(password)
        if (passwordError.length !== 0) {
            showRegisterFailed(passwordError)
            return
        }

        // 校验确认密码
        var confirmPasswordError = validateConfirmPassword(confirmPassword)
        if (confirmPasswordError.length !== 0) {
            showRegisterFailed(confirmPasswordError)
            return
        }

        // 密码需要与确认密码匹配
        if (password !== confirmPassword) {
            showRegisterFailed("两次输入的密码不一致")
            return
        }

        sig_register_http_req(username, password)
    }

    // 当关闭后，清空输入框内容
    onClosed: {
        clearForm()
    }

    // 右上角的关闭图标
    ShaderImage {
        id: closeImg
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.rightMargin: 20
        anchors.topMargin: 20
        source: "qrc:/img/topPage/close.png"
        effectColor: "white"

        onClicked: {
            registerPopup.close()
        }
    }

    // 内部放置的列
    Column {
        id: contentColumn
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: closeImg.bottom
        anchors.topMargin: 15
        spacing: 8

        // 中间的注册账号标题
        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "注册账号"
            color: "white"
            font.family: BasicConfig.defaultFont
            font.pixelSize: 20
            font.bold: true
        }

        // 用户名
        MyTextField {
            id: usernameItem
            width: 376
            height: 50
            frontText: "用户名："
            frontVisible: true
            frontTextWidth: 90
            innerBackText: "请输入用户名"
            textFieldWidth: 240
            pixelSize: 18
            clearEnable: true
        }

        // 密码
        MyTextField {
            id: passwordItem
            width: 376
            height: 50
            frontText: "密码："
            frontVisible: true
            frontTextWidth: 90
            innerBackText: "请输入密码"
            textFieldWidth: 240
            pixelSize: 18
            eyeEnable: true
            clearEnable: true
        }

        // 确认密码
        MyTextField {
            id: confirmPasswordItem
            width: 376
            height: 50
            frontText: "确认密码："
            frontVisible: true
            frontTextWidth: 90
            innerBackText: "请再次输入密码"
            textFieldWidth: 240
            pixelSize: 18
            eyeEnable: true
            clearEnable: true
        }

        // 注册的item，点击后，触发submit函数
        Item {
            width: 376
            height: 54

            MyBottom {
                anchors.centerIn: parent
                color: "green"
                labelText: "注册"
                labelColor: "#B0B0B0"

                onClicked: {
                    registerPopup.submit()
                }
            }
        }
    }
}
