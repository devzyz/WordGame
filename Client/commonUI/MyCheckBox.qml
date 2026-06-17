/********************************************
 *   auther : Zzzyz
 *   time : 2026-06-15
 *   description : 定义通用小方形选择框组件，用于登录和设置等轻量选项切换
*********************************************/
import QtQuick 2.15
import QtQuick.Controls
import "../basic"

Item {
    id: root

    property bool checked: false
    property string text: "选项"
    property int boxSize: 18
    property int pixelSize: 16
    property color textColor: "#C8CCD8"
    property color borderColor: "#C8CCD8"
    property color checkedColor: "#67C23A"
    property color hoverColor: "#FFFFFF"

    signal toggled(bool checked)

    width: box.width + label.width + 7
    height: Math.max(box.height, label.height)

    Rectangle {
        id: box
        width: root.boxSize
        height: root.boxSize
        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        color: root.checked ? root.checkedColor : "transparent"
        border.width: 2
        border.color: mouseArea.containsMouse ? root.hoverColor : root.borderColor
    }

    Label {
        id: label
        anchors.left: box.right
        anchors.leftMargin: 7
        anchors.verticalCenter: box.verticalCenter
        text: root.text
        color: mouseArea.containsMouse ? root.hoverColor : root.textColor
        font.family: BasicConfig.defaultFont
        font.pixelSize: root.pixelSize
        font.bold: true
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: containsMouse ? Qt.PointingHandCursor : Qt.ArrowCursor

        onClicked: {
            root.checked = !root.checked
            root.toggled(root.checked)
        }
    }
}
