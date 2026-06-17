import QtQuick 2.15
import QtQuick.Controls
import QtQuick.Controls.Basic
import "../basic"

// 自定义文本输入框
Item {
    id: item

    property string frontText: "提示语" // 文本框前面的提示语
    property bool frontVisible: false // 是否存在提示语
    property int frontTextWidth: -1 // 前置提示语固定宽度，小于0时自适应
    property string innerBackText: "请输入" // 输入框的背景输入提示
    property int textFieldWidth: 300 // 输入框的宽度
    property int pixelSize: 18 // 输入框的大小
    property bool eyeEnable: false // 输入框的隐藏与显示的眼睛，是否显示
    property bool clearEnable: false // 清空是否显示
    property alias text: textField.text // 设置文本框内的文本

    Item {
        anchors.centerIn: parent

        height: parent.height
        width: (item.frontVisible ? label.width + 5 : 0) + textField.width

        // 前置的提示语
        Label{
            id: label
            anchors.verticalCenter: parent.verticalCenter
            width: item.frontTextWidth > 0 ? item.frontTextWidth : implicitWidth
            horizontalAlignment: Text.AlignRight
            text: item.frontText
            font.pixelSize: item.pixelSize
            font.family: BasicConfig.defaultFont
            font.bold: true
            color: "white"
            visible: item.frontVisible
        }

        // 文本输入框
        TextField {
            id: textField
            placeholderText: item.innerBackText
            placeholderTextColor: "#B0B0B0"
            color: "white"
            width: item.textFieldWidth
            font.pixelSize: item.pixelSize
            font.family: BasicConfig.defaultFont
            font.bold: true
            anchors.left: item.frontVisible ? label.right : parent.left
            anchors.leftMargin: item.frontVisible ? 5 : 0
            anchors.verticalCenter: parent.verticalCenter
            echoMode: item.eyeEnable ? TextField.Password : TextField.Normal // 密码模式还是正常模式

            // 圆角背景
            background: Rectangle {
                radius: 5
                color: "#32323e"
            }
        }

        // 展示与不展示眼睛图标
        ShaderImage {
            id: eyeImage

            source: "qrc:/img/loginPopup/eyeNoShow.png"
            visible: item.eyeEnable ?
                         ( textField.text === "" ? false : true)
                                    : false
            anchors.right: clearImage.left
            anchors.rightMargin: 5
            anchors.verticalCenter: parent.verticalCenter

            property bool passwordShow: false

            // 点击后，密码模式切换
            onClicked: {
                if (eyeImage.passwordShow === false) {
                    eyeImage.passwordShow = true
                    eyeImage.source = "qrc:/img/loginPopup/eyeShow.png"
                    textField.echoMode = TextField.Normal
                } else {
                    eyeImage.passwordShow = false
                    eyeImage.source = "qrc:/img/loginPopup/eyeNoShow.png"
                    textField.echoMode = TextField.Password
                }
            }
        }

        // 清空内容图标
        ShaderImage {
            id: clearImage

            source: "qrc:/img/loginPopup/clear.png"
            visible: item.clearEnable ?
                         ( textField.text === "" ? false : true)
                                    : false
            anchors.right: textField.right
            anchors.rightMargin: 5
            anchors.verticalCenter: parent.verticalCenter

            onClicked: {
                textField.text = ""
            }
        }
    }
}
