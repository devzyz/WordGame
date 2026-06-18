/********************************************
 *   auther : Zzzyz
 *   time : 2026-06-17
 *   description : Slim progress bar for official book synchronization
*********************************************/
import QtQuick 2.15

// 官方词书同步进度条根组件。
Item {
    id: progressRoot

    width: 180
    height: 7

    property real value: 0
    property real clampedValue: Math.max(0, Math.min(1, value))
    property color trackColor: "#DDE7DF"
    property color progressColor: "#2E7D32"

    // 进度条轨道背景。
    Rectangle {
        id: progressTrack
        anchors.fill: parent
        radius: height / 2
        color: progressRoot.trackColor

        // 当前同步进度填充条。
        Rectangle {
            id: progressFill
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: progressTrack.width * progressRoot.clampedValue
            radius: height / 2
            color: progressRoot.progressColor
            visible: progressRoot.clampedValue > 0

            // 进度变化时平滑过渡填充宽度。
            Behavior on width {
                // 控制进度条宽度动画。
                NumberAnimation {
                    duration: 120
                    easing.type: Easing.OutQuad
                }
            }
        }
    }
}
