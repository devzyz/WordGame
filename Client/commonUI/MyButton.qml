import QtQuick 2.15
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Controls.Basic

Button {
    id: btn
    text: btn.btnText
    Layout.preferredWidth: 100
    Layout.preferredHeight: 36

    hoverEnabled: true

    property color btnPressColor: "#B0B0B0"
    property color btnHovColor: "#D0D0D0"
    property color btnDefColor: "#E0E0E0"
    property bool defFocus: false
    property string btnText: ""

    signal press()

    background: Rectangle {
        radius: 6
        color: {
            if (btn.down) {
                return btn.btnPressColor
            }else if (btn.hovered) {
                return btn.btnHovColor
            } else {
                return btn.btnDefColor
            }
        }
    }
    contentItem: Text {
        text: btn.text
        color: "#333333"
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        font.pixelSize: 14
    }

    HoverHandler {
        cursorShape: Qt.PointingHandCursor
    }

    onClicked: {
        btn.press()
    }

    Component.onCompleted: {
        if (btn.defFocus === true) {
            forceActiveFocus()
        }
    }
}
