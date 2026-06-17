import QtQuick 2.15
import "../../commonUI"
import "../../basic"

Rectangle {
    id: menuIconItem
    anchors.left: parent.left
    anchors.top: parent.top
    width: 40
    height: 50
    color: "#13131a"

    property bool menuDisplaySatus: true   // 左侧菜单栏展示状态，true 显示，false 未显示

    NumberAnimation {
        id: menuCloseNumAni
        target: leftMenuItem
        property: "leftMargin"
        duration: 500
        easing.type: Easing.InOutQuad

        to: BasicConfig.leftItemHovLeftMargin
    }

    // 菜单栏隐藏动画
    NumberAnimation {
        id: menuDisplayNumAni
        target: leftMenuItem
        property: "leftMargin"
        duration: 500
        easing.type: Easing.InOutQuad

        to: BasicConfig.leftItemDefLeftMargin
    }

    ShaderImage {
        id: menuimg
        anchors.centerIn: parent
        source: "qrc:/img/topPage/menu.png"
        effectColor: "white"

        onClicked: {
            if (menuIconItem.menuDisplaySatus) {
                menuCloseNumAni.start()
                menuIconItem.menuDisplaySatus = !menuIconItem.menuDisplaySatus
            }else {
                menuDisplayNumAni.start()
                menuIconItem.menuDisplaySatus = !menuIconItem.menuDisplaySatus
            }
        }
    }
}
