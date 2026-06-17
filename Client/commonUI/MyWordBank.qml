/********************************************
 *   auther : Zzzyz
 *   time : 2026-06-14
 *   description : 定义通用词书卡片组件，用于展示词书标题、状态和操作入口
*********************************************/
import QtQuick 2.15
import QtQuick.Effects
import QtQuick.Controls
import "../basic"

Item {
    id: item
    width: 226
    height: 140

    // 词书封面和本地词书基础信息，由 PracticePage 的本地词书列表传入。
    property string source: ""
    property int bookId: -1
    property int serverBookId: 0
    property int sourceType: 0
    property int bookVersion: 0
    property int latestVersion: 0
    property bool allowUpdate: true
    property string bookTitle: "未命名词书"
    property string bookDescription: "暂无描述"
    // deleteIsShow 控制当前卡片是否显示删除按钮；isDeleteStatus 控制整页是否处于删除模式。
    property bool deleteIsShow: false
    property bool isDeleteStatus: false
    property bool showVersion: serverBookId > 0 && sourceType !== 1
    property bool hasUpdate: showVersion && allowUpdate && !isDeleteStatus && latestVersion > bookVersion

    // 普通点击进入练习；删除点击交给外层页面打开确认框。
    signal clicked()
    signal deleteClicked(var bookId)
    signal updateClicked(var serverBookId)

    scale: isDeleteStatus ? 1.0 : (mouseArea.containsMouse ? 1.03 : 1.0)

    Item {
        id: innerItem
        anchors.fill: parent
        visible: false

        Image {
            id: img
            anchors.fill: parent
            fillMode: Image.PreserveAspectCrop

            sourceSize.width: 226 * 2
            sourceSize.height: 140 * 2
            asynchronous: true

            source: item.source
        }

        Rectangle {
            id: bottomBgRect

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: mouseArea.containsMouse ? 80 : 50
            color: "#CCFFFFFF"

            // 标题
            Label {
                id: titleLabel

                anchors.left: parent.left
                anchors.leftMargin: 13
                anchors.top: parent.top
                anchors.topMargin: 10

                text: bookTitle
                font.bold: true
                font.family: BasicConfig.defaultFont
                font.pixelSize: 16
                width: parent.width - 58
                elide: Text.ElideRight
            }

            // 描述
            Label {
                id: descriptionLabel

                anchors.left: parent.left
                anchors.top: titleLabel.bottom
                anchors.topMargin: 10
                anchors.leftMargin: 13

                text: bookDescription
                font.bold: true
                font.family: BasicConfig.defaultFont
                font.pixelSize: 12
                width: parent.width - 58
                elide: Text.ElideRight

                opacity: mouseArea.containsMouse ? 1 : 0

                Behavior on opacity {
                    NumberAnimation {
                        duration: 200
                        easing.type: Easing.InOutQuad
                    }
                }
            }

            Behavior on height {
                NumberAnimation {
                    duration: 200
                    easing.type: Easing.InOutQuad
                }
            }

            Image {
                id: rightArrow

                anchors.right: parent.right
                anchors.rightMargin: 10
                anchors.verticalCenter: parent.verticalCenter

                source: "qrc:/img/practice/rightArrow.png"

                opacity: mouseArea.containsMouse ? 1 : 0

                Behavior on opacity {
                    NumberAnimation {
                        duration: 200
                        easing.type: Easing.InOutQuad
                    }
                }
            }
        }
    }

    // 笼罩层
    Rectangle {
        id: maskRect
        anchors.fill: parent
        radius: 15
        visible: false
        layer.enabled: true
    }

    MultiEffect {
        id: multiImgEffect
        anchors.fill: parent
        source: innerItem
        maskEnabled: true
        maskSource: maskRect
    }

    Item {
        id: versionOverlay
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.leftMargin: 10
        anchors.topMargin: 10
        width: versionBadgeRow.implicitWidth + 16
        height: 22
        visible: item.showVersion

        Rectangle {
            anchors.fill: parent
            radius: 6
            color: "#DFFFFFFF"
        }

        Row {
            id: versionBadgeRow
            anchors.left: parent.left
            anchors.leftMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            height: 16
            spacing: 5

            Label {
                text: "v" + item.bookVersion
                color: "#2F3A2F"
                font.bold: true
                font.family: BasicConfig.defaultFont
                font.pixelSize: 11
                anchors.verticalCenter: parent.verticalCenter
            }

            Image {
                id: updateIcon
                width: 14
                height: 14
                anchors.verticalCenter: parent.verticalCenter
                source: "qrc:/img/practice/rightArrow.png"
                rotation: -90
                visible: item.hasUpdate
            }
        }
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        // 删除模式下禁用卡片普通点击，避免用户误进入练习页。
        hoverEnabled: !isDeleteStatus
        enabled: !isDeleteStatus
        cursorShape: containsMouse? Qt.PointingHandCursor : Qt.ArrowCursor

        onClicked: {
            var updatePos = item.mapFromItem(updateIcon, 0, 0)
            var updateLeft = updatePos.x
            var updateTop = updatePos.y
            var updateRight = updateLeft + updateIcon.width
            var updateBottom = updateTop + updateIcon.height
            if (item.hasUpdate
                    && mouse.x >= updateLeft && mouse.x <= updateRight
                    && mouse.y >= updateTop && mouse.y <= updateBottom) {
                item.updateClicked(item.serverBookId)
                return
            }

            // MyWordBank 是纯展示组件，不直接处理路由。
            item.clicked()
        }
    }

    // 删除按钮
    ShaderImage {
        id: deleteImg
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.topMargin: 4
        anchors.rightMargin: 4

        source: "qrc:/img/practice/delete.png"

        effectColor: "#F44336"
        defaultColor: "#E57373"

        opacity: deleteIsShow ? 1 : 0
        visible: deleteIsShow
        enabled: deleteIsShow
        hoverEnabled: deleteIsShow

        Behavior on opacity {
            NumberAnimation {
                duration: 200
                easing.type: Easing.InOutQuad
            }
        }

        onClicked: {
            // 只上报本地词书 ID，是否同步服务端解绑由 PracticePage 决定。
            item.deleteClicked(item.bookId)
        }
    }
}
