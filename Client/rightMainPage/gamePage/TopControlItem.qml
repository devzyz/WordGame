import QtQuick 2.15
import QtQuick.Controls
import "../../basic"
import "../../commonUI"

// 顶部的游戏设置等
Item {
    id: topControl
    anchors.left: parent.left
    anchors.right: parent.right
    anchors.top: parent.top
    height: 30

    property int bookId: 1
    property int category: 0
    property bool allowEdit: false
    property bool hasWord: true
    property int wordId: 1
    property int wordListIndex

    Row {
        spacing: 10
        anchors.right: parent.right
        anchors.rightMargin: 50
        width: 100

        // 插入
        ShaderImage {
            id: modifyImg
            anchors.verticalCenter: parent.verticalCenter
            source: "qrc:/img/wordGamePage/modify.png"
            effectColor: "white"
            visible: topControl.allowEdit && topControl.category === 1 && topControl.hasWord

            onClicked: {
                console.log("插入按钮被点击：", topControl.bookId)
            }
        }

        // 修改
        ShaderImage {
            id: practiceImg
            anchors.verticalCenter: parent.verticalCenter
            source: "qrc:/img/leftMenuPage/setting.png"
            effectColor: "white"
            visible: topControl.allowEdit && topControl.category === 1 && topControl.hasWord

            onClicked: {
                console.log("修改按钮被点击：", topControl.bookId)
            }
        }

        // 移出
        ShaderImage {
            id: removeImg
            anchors.verticalCenter: parent.verticalCenter
            source: "qrc:/img/wordGamePage/remove.png"
            effectColor: "white"
            visible: topControl.allowEdit && topControl.category === 1 && topControl.hasWord

            onClicked: {
                console.log("删除按钮被点击：", topControl.bookId)
                removeDialog.open()
            }
        }

        // 设置
        ShaderImage {
            id: settingImg
            anchors.verticalCenter: parent.verticalCenter
            source: "qrc:/img/wordGamePage/setting.png"
            effectColor: "white"

            onClicked: {
                console.log("设置按钮被点击：", topControl.bookId)
            }
        }
    }

    signal removeSuccess(int wordListIndex)

    MyDialog {
        id: removeDialog
        titleText: "提示窗口"
        messageText: "确认要进行删除操作吗？"

        onConfirmed: {
            if (!topControl.hasWord || topControl.wordId < 0) {
                return
            }

            var result = dbWordsLink.deleteWordById(topControl.wordId)
            if (result === false) {
                AppToast.show("删除失败，请重试！", BasicConfig.failedColor)
            } else {
                AppToast.show("删除成功", BasicConfig.successColor)
                topControl.removeSuccess(topControl.wordListIndex)
            }
        }

        onCancelled: {

        }
    }

    Popup {
        id: modifyPopup

        width: 400
        height: 400

        background: Rectangle {
            anchors.fill: parent
            radius: 10
            color: "#13131a"
        }
    }
}
