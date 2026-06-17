import QtQuick 2.15
import QtQuick.Controls
import "../basic"

Item {
    id: item
    width: label.implicitWidth + 10
    height: label.implicitHeight + 5

    property string innerLabel: "文本"
    property int pixelSize: 18
    property color defaultColor: "#B0B0B0"

    signal clicked()

    Label {
        id: label
        anchors.centerIn: parent
        font.bold: true
        font.pixelSize: item.pixelSize
        font.family: BasicConfig.defaultFont
        text: item.innerLabel
        color: item.defaultColor
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: containsMouse ? Qt.PointingHandCursor : Qt.ArrowCursor

        onEntered: {
            label.color = "white"
        }

        onExited: {
            label.color = item.defaultColor
        }

        onClicked: {
            item.clicked()
        }
    }
}
