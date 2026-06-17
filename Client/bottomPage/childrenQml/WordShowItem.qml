import QtQuick 2.15
import QtQuick.Controls
import "../../basic"

Item {
    id: currentWord
    height: parent.height
    width: parent.width

    property string wordText: "null"
    property string translateText: "null"


    Label {
        id: word
        anchors.verticalCenter: parent.verticalCenter
        anchors.left: parent.left
        anchors.leftMargin: 30
        font.bold: true
        font.family: BasicConfig.defaultFont
        font.pixelSize: 18
        text: wordText
        color: "white"
    }

    Label {
        id: translate
        anchors.verticalCenter: parent.verticalCenter
        anchors.right: parent.right
        anchors.rightMargin: 30
        font.bold: true
        font.family: BasicConfig.defaultFont
        font.pixelSize: 18
        text: translateText
        color: "white"
    }
}
