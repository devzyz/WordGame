pragma Singleton
import QtQuick 2.15

QtObject {
    readonly property color topImgDefaultColor: "#707070"
    readonly property color iconDefaultColor: "#707070"
    readonly property color topPageBgColor: "#2d2d37"
    readonly property color rightPageBgColor: "#2d2d37"
    readonly property color leftPageBgColor: "#13131a"
    readonly property color bottomPageBgColor: "#1a1a21"
    readonly property color loginPopupBgColor: "#13131a"
    readonly property string successColor: "#67C23A"
    readonly property string failedColor: "#F56C6C"

    readonly property string defaultFont: "微软雅黑 Light"

    readonly property int leftItemDefLeftMargin: 0
    readonly property int leftItemHovLeftMargin: -40

    property bool loginSatus: false
    property string username: ""
    property int autoBookId: 1
    property bool isRunning: false
}
