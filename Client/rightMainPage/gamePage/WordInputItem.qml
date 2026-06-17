import QtQuick 2.15
import "../../basic"

Item {
    id: showArea
    height: 100
    width: 300
    anchors.horizontalCenter: parent.horizontalCenter
    anchors.top: parent.top
    anchors.topMargin: 140

    property string targetWord: ""

    signal errorOccurred(int index)
    signal nextWord()

    // 获取焦点
    MouseArea {
        anchors.fill: parent
        onClicked: {
            textInput.forceActiveFocus()
        }
    }

    // 清空输入
    function clearTextInput() {
        textInput.text = ""
    }

    // 用于处理输入，将输入的字符单个显示到下面的repeater中
    TextInput {
        id: textInput
        visible: false
        focus: true
        maximumLength: showArea.targetWord.length + 1  // 限制最大长度

        validator: RegularExpressionValidator { regularExpression: /[a-zA-Z ]+/ }   // 限制输入字符种类
        inputMethodHints: Qt.ImhPreferLatin
        echoMode: TextInput.Password

        // 处理输入错误逻辑，当输入错误的时候，发送红色信号，并回退当前单词
        onTextEdited: {
            var currentPos = textInput.text.length - 1

            if (currentPos < 0) return

            // 下一个单词触发逻辑
            if (textInput.text.length > showArea.targetWord.length) {
                var lastChar = textInput.text.charAt(currentPos)

                if (lastChar === " ") {
                    showArea.nextWord()
                }else {
                    textInput.remove(currentPos, currentPos + 1)
                }

                return
            }

            var inputChar = textInput.text.charAt(currentPos)
            var targetChar = showArea.targetWord.charAt(currentPos)

            if (inputChar !== targetChar) {
                showArea.errorOccurred(currentPos)

                textInput.remove(currentPos, currentPos + 1)
            }
        }
    }

    Row {
        id: letterRow
        spacing: 10
        anchors.centerIn: parent

        Repeater {
            model: showArea.targetWord.length

            // 横线
            Item {
                id: underItem
                height: 40
                width: 20

                // 用户输入的字符
                property string userChar: (textInput.text.length > index) ?
                                              textInput.text.charAt(index) :
                                              ""

                // 当前位置的正确字符
                property string correctChar: showArea.targetWord.charAt(index)

                // 判断当前位置是否不显示
                property bool showChar: (userChar !== "") && (userChar !== correctChar)

                // 当前得光标是否要显示为红色
                property bool isRedState: false

                // 用于控制红色信号的刷新
                Timer {
                    id: errorTime
                    interval: 500
                    onTriggered: underItem.isRedState = false
                }

                // 触发错误信号
                Connections {
                    target: showArea
                    function onErrorOccurred(errorIndex) {
                        if (errorIndex === index) {
                            underItem.isRedState = true
                            errorTime.restart()
                        }
                    }
                }

                // 未输入状态下的横线
                Rectangle {
                    id: underLine

                    anchors.bottom: parent.bottom
                    width: parent.width
                    height: 3
                    color: underItem.isRedState? "#FF5555" : (index < textInput.text.length ? "white" : "#B0B0B0")


                    Behavior on color {
                        ColorAnimation {
                            duration: 300
                        }
                    }
                }

                // 输入后的单个字符
                Text{
                    id: singleLetter
                    anchors.centerIn: parent
                    anchors.verticalCenterOffset: 0 //上移一点
                    font.pixelSize: 24
                    font.bold: true
                    font.family: BasicConfig.defaultFont
                    text: underItem.showChar ? "" : underItem.userChar
                    color: "white"
                }
            }
        }
    }
}
