import QtQuick 2.15
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Effects
import QtQuick.Controls.Basic

Popup {
    id: root

    property string titleText: "提示窗口"
    property string messageText: "确认要进行此操作吗？"
    property bool cancelIsShow: true
    property bool confirmIsShow: true

    signal confirmed()  // 确认信号
    signal cancelled()  // 取消信号

    modal: true
    focus: true
    closePolicy: Popup.NoAutoClose   // 点击空白不关闭

    anchors.centerIn: Overlay.overlay

    // 弹窗背景色
    background: Rectangle {
        id: bgRect
        color: "#FFFFFF"
        radius: 12
        border.color: "#E0E0E0"
        border.width: 1
    }

    contentItem: ColumnLayout {
        spacing: 20
        width: 320

        //标题
        Label {
            text: root.titleText
            font.bold: true
            font.pixelSize: 18
            color: "#333333"
            Layout.fillWidth: true       // 宽度等于父容器
            horizontalAlignment: Text.AlignHCenter          // 居中对齐
        }

        // 内容
        Label {
            text: root.messageText
            font.pixelSize: 14
            color: "#666666"
            wrapMode: Text.Wrap    // 文字过长后换行
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            Layout.maximumWidth: 300 // 防止文字过长
        }

        //按钮
        RowLayout {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignHCenter
            spacing: 15
            Layout.topMargin: 10

            // 取消按钮
            MyButton {
                id: btnCancel

                btnPressColor: "#B0B0B0"
                btnHovColor: "#D0D0D0"
                btnDefColor: "#E0E0E0"
                defFocus: true
                btnText: "取消"

                visible: root.cancelIsShow

                onPress: {
                    root.cancelled()
                    root.close()
                }
            }

            // 确认按钮
            MyButton {
                id: btnConfirm

                btnDefColor: "#F44336"
                btnHovColor: "#D32F2F"
                btnPressColor: "#B71C1C"
                defFocus: false
                btnText: "确认"

                visible: root.confirmIsShow

                onPress: {
                    root.confirmed()
                    root.close()
                }
            }
        }
    }

    // 动画
    enter: Transition {
        NumberAnimation {
            property: "scale";
            from: 0.95;
            to: 1.0;
            duration: 150;
            easing.type: Easing.OutCubic
        }
        NumberAnimation {
            property: "opacity";
            from: 0.0;
            to: 1.0;
            duration: 150
        }
    }
    exit: Transition {
        NumberAnimation {
            property: "scale";
            from: 1.0;
            to: 0.95;
            duration: 100
        }
        NumberAnimation {
            property: "opacity";
            from: 1.0;
            to: 0.0;
            duration: 100
        }
    }
}
