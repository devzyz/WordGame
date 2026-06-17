import QtQuick 2.15
import "../../../basic"

// 顶部的导航栏
Item {
    id: topItem
    anchors.top: parent.top
    anchors.left: parent.left
    anchors.right: parent.right
    anchors.leftMargin: 20
    anchors.rightMargin: 20
    height: 40

    signal jumpYByIndex(int index)

    Row {
        id: topRow
        spacing: 10

        property int nowIndex: 0       // 当前选定了哪个区域
        property int enterIndex: -1    // 当前鼠标进入了哪个区域

        Repeater {
            model: ["个人信息","系统","自动单词播图","快捷键"]

            Item {
                height: 40
                width: innerText.implicitWidth + 10

                Text {
                    id: innerText
                    text: modelData
                    anchors.centerIn: parent
                    font.bold: true
                    font.pixelSize: 18
                    font.family: BasicConfig.defaultFont
                    color: {
                        if (index === topRow.nowIndex) {
                            return "white"
                        }else if (topRow.enterIndex === index) {
                            return "white"
                        }else {
                            return "#B0B0B0"
                        }
                    }
                }

                // 文字底部的横线提示
                Rectangle {
                    id: bottomLine

                    anchors.bottom: parent.bottom
                    anchors.horizontalCenter: parent.horizontalCenter

                    height: 2
                    width: innerText.implicitWidth

                    opacity: index === topRow.nowIndex ? 1.0 : 0.0

                    Behavior on opacity {
                        NumberAnimation {
                            duration: 200
                            easing.type: Easing.InOutQuad
                        }
                    }

                    color: "white"
                }

                MouseArea {
                    id: mouseArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: containsMouse ? Qt.PointingHandCursor : Qt.ArrowCursor

                    onEntered: {
                        topRow.enterIndex = index
                    }

                    onExited: {
                        topRow.enterIndex = -1
                    }

                    onClicked: {
                        topRow.nowIndex = index
                        topItem.jumpYByIndex(index)
                    }
                }
            }
        }
    }
}
