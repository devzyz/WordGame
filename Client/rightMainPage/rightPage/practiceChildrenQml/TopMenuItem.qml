import QtQuick 2.15
import "../../../commonUI"
import "../../../basic"

Item {
    id: topMenuItem
    anchors.left: parent.left
    anchors.right: parent.right
    anchors.top: parent.top
    height: 30

    property bool wordBankDeleteIsShow: false     // 接收外界的参数，用于确认当前应该显示删除 还是 确认

    signal removeImgSignal()    // 发送删除 / 确认被点击信号

    Row {
        anchors.right: parent.right
        height: parent.height
        width: 100
        spacing: 10

        ShaderImage {
            id: removeImg
            anchors.verticalCenter: parent.verticalCenter
            source: wordBankDeleteIsShow ? "qrc:/img/practice/complete.png" : "qrc:/img/practice/remove.png"
            effectColor: "white"
            defaultColor: BasicConfig.iconDefaultColor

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
