import QtQuick 2.15
import QtQuick.Controls

Item {
    id: item

    property string text: "无"
    property bool textIsShow: false
    property bool containsMouse: false

    ToolTip.text: text
    ToolTip.visible: textIsShow && containsMouse
    ToolTip.delay: 500  // 延迟显示
}
