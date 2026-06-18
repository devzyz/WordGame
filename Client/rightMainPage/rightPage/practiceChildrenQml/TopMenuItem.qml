import QtQuick 2.15
import "../../../commonUI"
import "../../../basic"

// 词书选择页顶部操作栏，负责切换删除/完成状态。
Item {
    id: topMenuItem
    anchors.left: parent.left
    anchors.right: parent.right
    anchors.top: parent.top
    height: 30

    property bool wordBankDeleteIsShow: false     // 接收外界的参数，用于确认当前应该显示删除 还是 确认

    signal removeImgSignal()    // 发送删除 / 确认被点击信号

    // 右侧操作按钮容器。
    Row {
        anchors.right: parent.right
        height: parent.height
        width: 100
        spacing: 10

        // 删除/完成状态切换按钮。
        ShaderImage {
            id: removeImg
            anchors.verticalCenter: parent.verticalCenter
            source: wordBankDeleteIsShow ? "qrc:/img/practice/complete.png" : "qrc:/img/practice/remove.png"
            effectColor: "white"
            defaultColor: BasicConfig.iconDefaultColor

            // 点击后切换图标颜色并通知外层页面。
            onClicked: {
                if (wordBankDeleteIsShow) {
                    effectColor = "white"
                    defaultColor = BasicConfig.iconDefaultColor
                }else {
                    effectColor = "#4CAF50"
                    defaultColor = "#2E7D32"
                }

                topMenuItem.removeImgSignal()
            }
        }
    }
}
