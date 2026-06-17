import QtQuick 2.15
import QtQuick.Controls
import "../../basic"

// 放置客户端的图标
Item {
    Item {
        id: rect
        anchors.centerIn: parent
        height: parent.height
        width: wordGameImg.implicitWidth + wordGameLabel.implicitWidth + 20

        // 放置客户端图标
        Image {
            id: wordGameImg
            anchors.left: parent.left
            source: "qrc:/img/loginPopup/wordGameIcon.png"
            anchors.verticalCenter: parent.verticalCenter
        }

        // 客户端名称
        Label {
            id: wordGameLabel
            text: "Word Game"
            anchors.left: wordGameImg.right
            anchors.leftMargin: 10
            font.pixelSize: 20
            font.bold: true
            font.family: BasicConfig.defaultFont
            color: "white"
            anchors.verticalCenter: parent.verticalCenter
        }
    }
}
