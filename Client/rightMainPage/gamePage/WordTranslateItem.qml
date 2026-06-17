import QtQuick 2.15
import "../../basic"

Item {
    id: showTranslate
    property string targetWordTranslate: ""

    Text {
        id: wordTranslateText
        anchors.centerIn: parent
        font.bold: true
        font.family: BasicConfig.defaultFont
        font.pixelSize: 24
        text: showTranslate.targetWordTranslate
        color: "white"
    }
}
