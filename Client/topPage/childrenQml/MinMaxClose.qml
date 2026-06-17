import QtQuick 2.15
import "../../commonUI"

Item {
    Row {
        spacing: 5
        anchors.verticalCenter: parent.verticalCenter

        // 窗口最小化
        ShaderImage {
            id: minImg
            anchors.verticalCenter: parent.verticalCenter
            source: "qrc:/img/topPage/min.png"
            effectColor: "white"
            onClicked: {
                window.showMinimized()
            }
        }

        // 窗口最大化
        // 奇数次点击最大化，偶数次点击最小化  TODO
        ShaderImage {
            id: maxImg
            anchors.verticalCenter: parent.verticalCenter
            source: "qrc:/img/topPage/max.png"
            effectColor: "white"
            onClicked: {
                window.showMaximized()
            }
        }

        // 窗口关闭
        ShaderImage {
            id: closeImg
            anchors.verticalCenter: parent.verticalCenter
            source: "qrc:/img/topPage/close.png"
            effectColor: "white"
            pormptText: "关闭"
            pormptTextIsShow: false
            onClicked: {
                window.close()
            }
        }
    }
}
