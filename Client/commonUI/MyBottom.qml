import QtQuick 2.15
import QtQuick.Controls
import "../basic"

Rectangle {
    id: rect

    height: label.implicitHeight + 20
    width: label.implicitWidth + 60
    radius: 10

    property string labelText: "无"
    property int pixelSize: 18
    property color labelColor: "#B0B0B0"

    signal clicked()

    // 按钮显示的文本
    Label {
        id: label
        anchors.centerIn: parent
        text: rect.labelText
        font.family: BasicConfig.defaultFont
        font.pixelSize: rect.pixelSize
        font.bold: true
        color: rect.labelColor
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: containsMouse? Qt.PointingHandCursor : Qt.ArrowCursor

        onEntered: {
            label.color = "white"
        }

        onExited: {
            label.color = rect.labelColor
        }

        onClicked: {
            rect.clicked()
        }
    }
}
