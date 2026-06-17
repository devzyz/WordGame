/********************************************
 *   auther : Zzzyz
 *   time : 2026-06-14
 *   description : 定义通用模式选择项组件，用于练习和竞赛模式入口展示
*********************************************/
import QtQuick 2.15
import QtQuick.Effects
import QtQuick.Controls
import "../basic"

Item {
    id: item
    width: 200
    height: 124

    property string titleText: ""
    property string descriptionText: ""
    property string source: "qrc:/img/practice/default.jpg"
    property color titleColor: "#222222"
    property color descriptionColor: "#333333"
    property bool enableClick: true
    property bool showVersion: false
    property string versionText: ""
    property bool showUpdateIcon: false

    signal clicked()
    signal updateClicked()

    scale: mouseArea.containsMouse && enableClick ? 1.03 : 1.0
    opacity: enableClick ? 1.0 : 0.65

    Item {
        id: innerItem
        anchors.fill: parent
        visible: false

        Image {
            id: coverImg
            anchors.fill: parent
            fillMode: Image.PreserveAspectCrop
            sourceSize.width: item.width * 2
            sourceSize.height: item.height * 2
            asynchronous: true
            source: item.source
        }

        Rectangle {
            id: bottomBgRect
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: mouseArea.containsMouse && item.enableClick ? (item.showVersion ? 82 : 72) : (item.showVersion ? 54 : 46)
            color: "#CCFFFFFF"

            Label {
                id: titleLabel
                anchors.left: parent.left
                anchors.leftMargin: 13
                anchors.top: parent.top
                anchors.topMargin: 10
                anchors.right: parent.right
                anchors.rightMargin: 38
                text: item.titleText
                color: item.titleColor
                font.family: BasicConfig.defaultFont
                font.pixelSize: 15
                font.bold: true
                elide: Text.ElideRight
            }

            Row {
                id: versionRow
                anchors.left: parent.left
                anchors.leftMargin: 13
                anchors.top: titleLabel.bottom
                anchors.topMargin: 5
                height: 15
                spacing: 5
                visible: item.showVersion

                Label {
                    text: item.versionText
                    color: item.descriptionColor
                    font.family: BasicConfig.defaultFont
                    font.pixelSize: 10
                    font.bold: true
                }

                Image {
                    width: 13
                    height: 13
                    anchors.verticalCenter: parent.verticalCenter
                    source: "qrc:/img/practice/rightArrow.png"
                    rotation: -90
                    visible: item.showUpdateIcon

                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: item.showUpdateIcon
                        enabled: item.showUpdateIcon
                        cursorShape: containsMouse ? Qt.PointingHandCursor : Qt.ArrowCursor

                        onClicked: {
                            item.updateClicked()
                        }
                    }
                }
            }

            Label {
                anchors.left: parent.left
                anchors.top: item.showVersion ? versionRow.bottom : titleLabel.bottom
                anchors.topMargin: item.showVersion ? 5 : 10
                anchors.leftMargin: 13
                anchors.right: parent.right
                anchors.rightMargin: 38
                text: item.descriptionText
                color: item.descriptionColor
                font.family: BasicConfig.defaultFont
                font.pixelSize: 11
                font.bold: true
                elide: Text.ElideRight
                opacity: mouseArea.containsMouse && item.enableClick ? 1 : 0

                Behavior on opacity {
                    NumberAnimation {
                        duration: 200
                        easing.type: Easing.InOutQuad
                    }
                }
            }

            Image {
                anchors.right: parent.right
                anchors.rightMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                source: "qrc:/img/practice/rightArrow.png"
                opacity: mouseArea.containsMouse && item.enableClick ? 1 : 0

                Behavior on opacity {
                    NumberAnimation {
                        duration: 200
                        easing.type: Easing.InOutQuad
                    }
                }
            }

            Behavior on height {
                NumberAnimation {
                    duration: 200
                    easing.type: Easing.InOutQuad
                }
            }
        }
    }

    Rectangle {
        id: maskRect
        anchors.fill: parent
        radius: 15
        visible: false
        layer.enabled: true
    }

    MultiEffect {
        anchors.fill: parent
        source: innerItem
        maskEnabled: true
        maskSource: maskRect
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: item.enableClick
        enabled: item.enableClick
        cursorShape: containsMouse ? Qt.PointingHandCursor : Qt.ArrowCursor

        onClicked: {
            item.clicked()
        }
    }
}
