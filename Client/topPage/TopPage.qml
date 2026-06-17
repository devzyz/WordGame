import QtQuick 2.15
import QtQuick.Controls
import "../commonUI"
import "../basic"
import "./childrenQml"

/*
    顶部的状态栏
*/

Rectangle {
    id: topPage

    // 菜单按钮
    MenuIconRect {
        id: menuIconItem
        anchors.left: parent.left
        anchors.top: parent.top
        width: 40
        height: 50
    }

    // 右侧一部分
    Item {
        anchors.left: menuIconItem.right
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom

        // back
        BackItem {
            id: backItem
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 30
        }

        //window move
        MouseArea {
            anchors.left: backItem.right
            anchors.right: authTestButton.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            property point clickPos : "0,0"
            onPressed: function(mouse) {
                clickPos = Qt.point(mouse.x, mouse.y)
            }
            onPositionChanged: function(mouse) {
                let delta = Qt.point(mouse.x - clickPos.x, mouse.y - clickPos.y)
                window.x += delta.x
                window.y += delta.y
            }
        }

        // JWT鉴权测试按钮
        MyBottom {
            id: authTestButton
            anchors.right: loginItem.left
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            height: 28
            width: 70
            radius: 6
            color: "#363642"
            labelText: "测试"
            labelColor: "#B0B0B0"
            pixelSize: 12

            onClicked: {
                authMgr.TestJwtAuth()
            }
        }

        //登录区域的item
        LoginRect {
            id: loginItem
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.right: maxMinCloseItem.left
            anchors.rightMargin: 20
            color: "transparent"
            width: 100
        }

        //分割线
        Item {
            id: splitLineItem
            anchors.left: loginItem.right
            anchors.right: maxMinCloseItem.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            Rectangle {
                id: splitLine
                anchors.centerIn: parent
                width: 1
                height: 25
                color: "#515151"
            }
        }

        // 右侧的最小化、最大化、关闭
        MinMaxClose {
            id: maxMinCloseItem
            anchors.right: parent.right
            anchors.rightMargin: 30
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 60
        }
    }
}
