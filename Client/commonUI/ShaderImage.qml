import QtQuick 2.15
import QtQuick.Controls
import "../basic"

/*
    Change icon color on hover
    from BasicConfig.topImgDefault to effectColor
*/

Item {
    id: shaderImage
    height: img.implicitHeight > 0 ? img.implicitHeight : 30
    width: img.implicitWidth > 0 ? img.implicitWidth : 30

    property alias source: img.source // 图片的资源
    property color effectColor: "white" // hover后的颜色
    property color innerDefaultColor: BasicConfig.iconDefaultColor // 组件默认喷绘的颜色
    property alias defaultColor: shaderImage.innerDefaultColor // 外部通过更新这个，关联到内部的默认颜色
    property alias hoverEnabled: mouseArea_shaderImage.hoverEnabled //是否是可交互的
    property string promptText: "无"
    property alias pormptText: shaderImage.promptText
    property bool promptTextIsShow: false
    property alias pormptTextIsShow: shaderImage.promptTextIsShow
    property int imgDuration: 150 // 颜色变化的动画时间
    property bool forceColor: false // 强制只显示一个颜色

    signal clicked() // 被点击后发出信号

    MyToolTip {
        text: promptText
        textIsShow: promptTextIsShow && mouseArea_shaderImage.hoverEnabled
        containsMouse: mouseArea_shaderImage.containsMouse
    }

    // 背景图片
    Image {
        id: img
        anchors.verticalCenter: parent.verticalCenter
        visible: false
    }

    ShaderEffect {
        id: shaderEffect
        anchors.fill: parent
        visible: img.status === Image.Ready

        property color effectColor: shaderImage.forceColor ? shaderImage.effectColor : (mouseArea_shaderImage.containsMouse ? shaderImage.effectColor : shaderImage.innerDefaultColor)
        property variant source: img

        Behavior on effectColor {
            ColorAnimation {
                duration: imgDuration
                easing.type: Easing.InOutQuad
            }
        }

        fragmentShader: "qrc:/utils/shader/ImageColorChange.frag.qsb"
    }

    MouseArea {
        id: mouseArea_shaderImage
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: containsMouse ? Qt.PointingHandCursor: Qt.ArrowCursor

        onClicked: {
            shaderImage.clicked()
        }
    }
}
