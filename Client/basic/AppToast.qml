pragma Singleton
import QtQuick 2.15

// 单例提示信号
QtObject {
    signal sig_show_toast(var message, var textColor, var duration)

    // 发送信号
    function show(message, textColor = "#333333", duration = -1) {
        sig_show_toast(message, textColor, duration)
    }
}
