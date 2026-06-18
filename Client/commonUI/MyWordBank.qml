/********************************************
 *   auther : Zzzyz
 *   time : 2026-06-14
 *   description : 定义通用词书卡片组件，用于展示词书标题、状态和操作入口
*********************************************/
import QtQuick 2.15
import QtQuick.Effects
import QtQuick.Controls
import "../basic"

// 本地词书卡片组件，展示词书封面、版本、更新和删除入口。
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

    // 离屏渲染卡片主体内容，供 MultiEffect 做圆角遮罩。
    Item {
        id: innerItem
        anchors.fill: parent
        visible: false

        // 展示词书封面图片。
        Image {
            id: img
            anchors.fill: parent
            fillMode: Image.PreserveAspectCrop

            sourceSize.width: 226 * 2
            sourceSize.height: 140 * 2
            asynchronous: true

            source: item.source
        }

        // 封面底部信息浮层，悬停时展开描述。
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

                // 描述文字悬停显示时做淡入淡出。
                Behavior on opacity {
                    // 控制描述文字透明度动画。
                    NumberAnimation {
                        duration: 200
                        easing.type: Easing.InOutQuad
                    }
                }
            }

            // 底部信息浮层高度随悬停状态过渡。
            Behavior on height {
                // 控制底部信息浮层高度动画。
                NumberAnimation {
                    duration: 200
                    easing.type: Easing.InOutQuad
                }
            }

            // 卡片右侧进入箭头。
            Image {
                id: rightArrow

                anchors.right: parent.right
                anchors.rightMargin: 10
                anchors.verticalCenter: parent.verticalCenter

                source: "qrc:/img/practice/rightArrow.png"

                opacity: mouseArea.containsMouse ? 1 : 0

                // 进入箭头随悬停状态淡入淡出。
                Behavior on opacity {
                    // 控制进入箭头透明度动画。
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

    // 对离屏卡片主体应用圆角遮罩效果。
    MultiEffect {
        id: multiImgEffect
        anchors.fill: parent
        source: innerItem
        maskEnabled: true
        maskSource: maskRect
    }

    // 离屏渲染卡片主体内容，供 MultiEffect 做圆角遮罩。
    // 版本角标容器，官方词书才显示。
    // 离屏渲染卡片主体内容，供 MultiEffect 做圆角遮罩。
    // 离屏渲染卡片主体内容，供 MultiEffect 做圆角遮罩。
    Item {
        id: versionOverlay
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.leftMargin: 10
        anchors.topMargin: 10
        width: versionBadgeRow.implicitWidth + 16
        height: 22
        visible: item.showVersion

        // 封面底部信息浮层，悬停时展开描述。
        // 版本角标背景。
        // 封面底部信息浮层，悬停时展开描述。
        // 封面底部信息浮层，悬停时展开描述。
        Rectangle {
            anchors.fill: parent
            radius: 6
            color: "#DFFFFFFF"
        }

        // 版本号和更新图标横向排列。
        Row {
            id: versionBadgeRow
            anchors.left: parent.left
            anchors.leftMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            height: 16
            spacing: 5

            // 显示当前本地词书版本号。
            Label {
                text: "v" + item.bookVersion
                color: "#2F3A2F"
                font.bold: true
                font.family: BasicConfig.defaultFont
                font.pixelSize: 11
                anchors.verticalCenter: parent.verticalCenter
            }

            // 有新版本时显示更新入口图标。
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

    // 处理卡片点击和版本更新图标点击。
    MouseArea {
        id: mouseArea
        anchors.fill: parent
        // 删除模式下禁用卡片普通点击，避免用户误进入练习页。
        hoverEnabled: !isDeleteStatus
        enabled: !isDeleteStatus
        cursorShape: containsMouse? Qt.PointingHandCursor : Qt.ArrowCursor

        // 点击更新图标时触发更新，否则打开词书练习页。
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

        // 删除按钮显示/隐藏时做透明度过渡。
        Behavior on opacity {
            // 控制删除按钮透明度动画。
            NumberAnimation {
                duration: 200
                easing.type: Easing.InOutQuad
            }
        }

        // 删除按钮点击后把本地词书 ID 交给外层确认流程。
        onClicked: {
            // 只上报本地词书 ID，是否同步服务端解绑由 PracticePage 决定。
            item.deleteClicked(item.bookId)
        }
    }
}
