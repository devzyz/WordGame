/********************************************
 *   auther : Zzzyz
 *   time : 2026-06-15
 *   description : 定义登录、注册入口和忘记密码弹窗，登录网络请求委托给AuthMgr处理
*********************************************/
import QtQuick 2.15
import QtQuick.Controls
import "../basic"
import "../commonUI"
import "./loginPopup"

// 点击登录后出现的弹窗
Popup {
    id: loginPopup

    signal sig_login_http_req(string username, string password, bool autoLogin)

    /*
     * clearForm清空登录表单
     */
    function clearForm() {
        usernameItem.text = ""
        passwordItem.text = ""
        autoLoginCheck.checked = false
    }

    // 打开的时候，清空弹出框
    onOpened: {
        clearForm()
    }

    // 错误提示
    function showLoginFailed(message) {
        AppToast.show(message, BasicConfig.failedColor)
    }

    // 重置密码错误检查
    function validateResetPassword(value) {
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
            return "密码至少包含两种字符类型"
        }

        return ""
    }

    // 点击确认重置后，触发这里的提交
    function submitResetPassword() {
        var newPassword = resetNewPasswordItem.text
        var confirmPassword = resetConfirmPasswordItem.text
        var passwordError = validateResetPassword(newPassword)
        if (passwordError.length !== 0) {
            showLoginFailed(passwordError)
            return
        }

        if (newPassword !== confirmPassword) {
            showLoginFailed("两次输入的密码不一致")
            return
        }

        authMgr.ResetPassword(resetPasswordPopup.targetUsername, newPassword, confirmPassword)
    }

    // 登录提交时进行校验
    // todo... 后续可以做成实时校验，当用户输入完成后，马上对输入的数据进行校验
    function submit() {
        var username = usernameItem.text.trim()
        var password = passwordItem.text
        // 账号校验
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
                return "密码至少包含两种字符类型"
            }

            return ""
        }

        // 校验登录账号
        var errUsername = validateUsername(username)
        if (errUsername.length !== 0) {
            showLoginFailed(errUsername)
            return
        }

        // 校验登录密码
        var errPassword = validatePassword(password)
        if (errPassword.length !== 0) {
            showLoginFailed(errPassword)
            return
        }

        // 校验成功，发送http请求
        sig_login_http_req(username, password, autoLoginCheck.checked)
    }

    // 登录请求入口：表单校验通过后，从这里进入C++网络层
    onSig_login_http_req: function(username, password, autoLogin) {
        authMgr.Login(username, password, autoLogin)
    }

    // 登录的背景框
    background: Rectangle {
        anchors.fill: parent
        radius: 10
        color: BasicConfig.loginPopupBgColor
    }
    // 登录弹窗关闭
    ShaderImage {
        id: closeImg
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.rightMargin: 20
        anchors.topMargin: 20
        source: "qrc:/img/topPage/close.png"
        effectColor: "white"
        onClicked: {
            loginPopup.close()
        }
    }

    Column {
        id: loginCol
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: closeImg.bottom
        anchors.topMargin: 15
        spacing: 5
        height: 300

        // 客户端图标和名称
        ClientIconName {
            id: wordGameIconItem
            anchors.horizontalCenter: parent.horizontalCenter
            height: 30
            width: 300
        }

        // 账号输入框
        MyTextField {
            id: usernameItem
            width: 376
            height: 50

            frontText: "账号："
            frontVisible: true
            innerBackText: "请输入账号"
            textFieldWidth: 300
            pixelSize: 18
            eyeEnable: false
            clearEnable: true // 清空图标
        }

        // 密码输入框
        MyTextField {
            id: passwordItem
            width: 376
            height: 50

            frontText: "密码："
            frontVisible: true
            innerBackText: "请输入密码"
            textFieldWidth: 300
            pixelSize: 18
            eyeEnable: true // 眼睛图标
            clearEnable: true // 清空图标
        }

        // 自动登录，忘记密码和注册入口
        Item {
            id: loginToolItem
            width: 376
            height: 30

            MyCheckBox {
                id: autoLoginCheck
                anchors.left: parent.left
                anchors.leftMargin: 66
                anchors.verticalCenter: parent.verticalCenter
                text: "自动登录"
                boxSize: 18
                pixelSize: 18
                textColor: "#B0B0B0"
                borderColor: "#B0B0B0"
                checkedColor: "#67C23A"
                hoverColor: "white"
            }

            FPassWordAndRegister {
                id: fPassWordAndRegister
                width: 126
                height: parent.height
                anchors.right: parent.right
                anchors.rightMargin: 8
                anchors.verticalCenter: parent.verticalCenter

                onSig_register_clicked: {
                    registerPopup.open()
                }

                onSig_forget_password_clicked: {
                    var username = usernameItem.text.trim()
                    if (username.length === 0) {
                        showLoginFailed("请先输入账号")
                        return
                    }

                    resetPasswordPopup.openForUsername(username)
                }
            }
        }

        // 登录
        Item {
            id: loginItem
            width: 376
            height: 50

            MyBottom {
                id: loginBtn
                anchors.centerIn: parent
                color: "green"

                labelText: "登录"
                labelColor: "#B0B0B0"

                onClicked: {
                    loginPopup.submit()
                }
            }
        }
    }

    // 监听authMgr的请求结果，只在QML层处理界面状态和Toast
    Connections {
        target: authMgr

        // 登录成功信号
        function onSig_login_success(username, icon) {
            icon
            BasicConfig.loginSatus = true
            BasicConfig.username = username
            AppToast.show("登录成功", BasicConfig.successColor)
            loginPopup.close()
        }

        // 注册成功槽函数
        function onSig_register_success() {
            AppToast.show("注册成功，请登录", BasicConfig.successColor)
            registerPopup.close()
        }

        // 注册/登录出现错误
        function onSig_authmgr_error(message) {
            AppToast.show(message, BasicConfig.failedColor)
        }

        function onSig_reset_password_success() {
            resetPasswordPopup.close()
            AppToast.show("密码重置成功，请重新登录", BasicConfig.successColor)
        }
    }

    RegisterPopup {
        id: registerPopup

        // 注册弹窗校验通过后，同样把请求交给C++AuthManager
        onSig_register_http_req: function(username, password) {
            authMgr.RegisterUser(username, password)
        }
    }

    // 重置密码弹出框
    Popup {
        id: resetPasswordPopup

        property string targetUsername: ""

        width: 400
        height: 260
        modal: true
        focus: true
        closePolicy: Popup.CloseOnEscape
        anchors.centerIn: Overlay.overlay

        // 调用后，对弹出框进行清空
        function openForUsername(username) {
            targetUsername = username
            resetNewPasswordItem.text = ""
            resetConfirmPasswordItem.text = ""
            open()
        }

        background: Rectangle {
            anchors.fill: parent
            radius: 10
            color: BasicConfig.loginPopupBgColor
            border.color: "#3A3D49"
            border.width: 1
        }

        Column {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 22
            spacing: 12

            // 重置密码标题
            Label {
                width: parent.width
                text: "重置密码：" + resetPasswordPopup.targetUsername
                color: "#FFFFFF"
                font.family: BasicConfig.defaultFont
                font.pixelSize: 20
                font.bold: true
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
            }
            // 新密码输入框
            MyTextField {
                id: resetNewPasswordItem
                width: 356
                height: 50
                frontText: "新密码："
                frontVisible: true
                frontTextWidth: 96
                innerBackText: "请输入新密码"
                textFieldWidth: 230
                pixelSize: 16
                eyeEnable: true
                clearEnable: true
            }
            // 确认密码输入框
            MyTextField {
                id: resetConfirmPasswordItem
                width: 356
                height: 50
                frontText: "确认密码："
                frontVisible: true
                frontTextWidth: 96
                innerBackText: "请再次输入新密码"
                textFieldWidth: 230
                pixelSize: 16
                eyeEnable: true
                clearEnable: true
            }

            // 取消与确认按钮
            Row {
                anchors.right: parent.right
                spacing: 10

                MyButton {
                    width: 78
                    btnText: "取消"

                    onPress: {
                        resetPasswordPopup.close()
                    }
                }

                MyButton {
                    width: 78
                    btnText: "确认"
                    btnDefColor: "#C8E6C9"
                    btnHovColor: "#A5D6A7"
                    btnPressColor: "#81C784"

                    onPress: {
                        loginPopup.submitResetPassword()
                    }
                }
            }
        }
    }
}

