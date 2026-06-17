import QtQuick 2.15
import QtQuick.Controls
import "../../../basic"
import "../../../commonUI"

Item {
    id: addBooksItem
    width: 226
    height: 140

    property bool wordBankDeleteIsShow: false

    signal clicked()

    scale: mouseArea_addBooksItem.containsMouse ? 1.03 : 1.0
    opacity: wordBankDeleteIsShow ? 0.0 : 1.0

    // Behavior on opacity {
    //     NumberAnimation {
    //         duration: 200
    //         easing.type: Easing.InOutQuad
    //     }
    // }

    Rectangle {
        anchors.fill: parent
        radius: 15

        color: mouseArea_addBooksItem.containsMouse ? "#464655" : "#363642";

        Behavior on color {
            ColorAnimation {
                duration: 200
                easing.type: Easing.InOutQuad
            }
        }

        ShaderImage {
            id: addImg
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: 30
            source: "qrc:/img/practice/add.png"
            hoverEnabled: false
            forceColor: true
        }

        Label {
            id: addText
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: addImg.bottom
            anchors.topMargin: 5
            text: "添加词库"
            font.bold: true
            font.family: BasicConfig.defaultFont
            font.pixelSize: 18
            color: "white"
        }
    }

    MouseArea {
        id: mouseArea_addBooksItem
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: containsMouse? Qt.PointingHandCursor : Qt.ArrowCursor

        onClicked: {
            addBooksItem.clicked()
        }
    }
}
