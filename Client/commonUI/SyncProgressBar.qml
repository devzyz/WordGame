/********************************************
 *   auther : Zzzyz
 *   time : 2026-06-17
 *   description : Slim progress bar for official book synchronization
*********************************************/
import QtQuick 2.15

Item {
    id: progressRoot

    width: 180
    height: 7

    property real value: 0
    property real clampedValue: Math.max(0, Math.min(1, value))
    property color trackColor: "#DDE7DF"
    property color progressColor: "#2E7D32"

    Rectangle {
        id: progressTrack
        anchors.fill: parent
        radius: height / 2
        color: progressRoot.trackColor

        Rectangle {
            id: progressFill
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: progressTrack.width * progressRoot.clampedValue
            radius: height / 2
            color: progressRoot.progressColor
            visible: progressRoot.clampedValue > 0

            Behavior on width {
                NumberAnimation {
                    duration: 120
                    easing.type: Easing.OutQuad
                }
            }
        }
    }
}
