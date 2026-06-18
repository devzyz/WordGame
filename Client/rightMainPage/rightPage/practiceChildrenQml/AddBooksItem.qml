import QtQuick 2.15
import QtQuick.Controls
import "../../../basic"
import "../../../commonUI"

// 添加词库入口卡片，负责打开词书导入弹窗。
Item {
    id: addBooksItem
    width: 226
    height: 140

    property bool wordBankDeleteIsShow: false

    signal clicked()

    scale: mouseArea_addBooksItem.containsMouse ? 1.03 : 1.0
    opacity: wordBankDeleteIsShow ? 0.0 : 1.0

    // Behavior on opacity {
    //     NumberAnimation {
    //         duration: 200
    //         easing.type: Easing.InOutQuad
    //     }
    // }

    // 绘制添加词库卡片背景和内容。
    Rectangle {
        anchors.fill: parent
        radius: 15

        color: mouseArea_addBooksItem.containsMouse ? "#464655" : "#363642";

        // 平滑切换卡片悬停背景色。
        Behavior on color {
            // 控制背景色过渡动画。
            ColorAnimation {
                duration: 200
                easing.type: Easing.InOutQuad
            }
        }

        // 显示添加图标。
        ShaderImage {
            id: addImg
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: 30
            source: "qrc:/img/practice/add.png"
            hoverEnabled: false
            forceColor: true
        }

        // 显示添加词库文案。
        Label {
            id: addText
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: addImg.bottom
            anchors.topMargin: 5
            text: "添加词库"
            font.bold: true
            font.family: BasicConfig.defaultFont
            font.pixelSize: 18
            color: "white"
        }
    }

    // 接收添加词库卡片点击事件。
    MouseArea {
        id: mouseArea_addBooksItem
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: containsMouse? Qt.PointingHandCursor : Qt.ArrowCursor

        // 点击后把操作交给外层练习页处理。
        onClicked: {
            addBooksItem.clicked()
        }
    }
}
