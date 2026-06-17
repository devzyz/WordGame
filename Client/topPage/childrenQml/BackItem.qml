import QtQuick 2.15
import "../../commonUI"
import "../../basic"

Item {
    // 返回
    ShaderImage {
        id: backImg
        anchors.centerIn: parent
        source: "qrc:/img/topPage/back.png"
        effectColor: "white"

        onClicked: {
            AppRouter.back()
        }
    }
}
