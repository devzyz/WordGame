import QtQuick 2.15
import "../basic"

Rectangle {
    id: root

    property alias message: textControl.text
    property int duration: 2000

    height: 60
    width: textControl.implicitWidth + 60
    radius: 20
    color: "#FFFFFF"
    border.color: "#E0E0E0"
    border.width: 1
    opacity: 0
    visible: opacity > 0
    z: 100

    // 提示文本
    Text {
        id: textControl
        anchors.centerIn: parent
        color: "#333333"
        font.pixelSize: 18
        font.family: BasicConfig.defaultFont
        font.bold: true
    }

    function show(text, textColor = "#333333", duration = -1) {
        if (duration !== -1) hideTimer.interval = duration
        textControl.color = textColor
        root.message = text;
        fadeAnimation.stop();  // 如果正在消失，打断它
        showAnimation.start()  // 执行显示动画
        hideTimer.restart();   // 重新开始倒计时
    }

    // 定时器
    Timer {
        id: hideTimer
        interval: root.duration
        onTriggered: fadeAnimation.start()
    }

    // 定时器结束后，调用此消失动画
    NumberAnimation {
        id: fadeAnimation
        target: root
        property: "opacity"
        to: 0
        duration: 500
        easing.type: Easing.InOutQuad
    }

    // 执行显示动画
    ParallelAnimation  {
        id: showAnimation
        NumberAnimation {
            target: root
            property: "opacity"
            to: 1
            duration: 200
            easing.type: Easing.OutBack
        }

        NumberAnimation {
            target: root
            property: "anchors.bottomMargin"
            from: 10   // 强制从10开始
            to: 15
            duration: 200
            easing.type: Easing.OutBack
        }
    }
}
