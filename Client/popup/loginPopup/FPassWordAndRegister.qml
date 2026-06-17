import QtQuick 2.15
import "../../commonUI"

Item {
    signal sig_forget_password_clicked()
    signal sig_register_clicked()

    // 忘记密码的label
    MyLabel {
        id: forgetPassword
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter

        innerLabel: "忘记密码"
        defaultColor: "#B0B0B0"

        onClicked: {
            sig_forget_password_clicked()
        }
    }

    // 中间的分割线
    Item {
        id: splitLineItem
        anchors.left: register.right
        anchors.right: forgetPassword.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom

        Rectangle {
            id: splitLine
            anchors.centerIn: parent
            width: 1
            height: 15
            color: "#B0B0B0"
        }
    }

    // 注册的label
    MyLabel {
        id: register
        anchors.right: forgetPassword.left
        anchors.rightMargin: 10
        anchors.verticalCenter: forgetPassword.verticalCenter

        innerLabel: "注册"
        defaultColor: "#B0B0B0"

        onClicked: {
            sig_register_clicked()
        }
    }
}
