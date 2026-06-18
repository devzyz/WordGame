import QtQuick 2.15
import QtQuick.Controls
import "../commonUI"
import "../basic"
import "./gamePage"

Item {
    id: wordGamePage

    property int bookId: 1
    property int category: 0
    property int state: 0
    property bool allowEdit: false
    property var fullWordList: []
    readonly property bool hasWords: fullWordList.length > 0

    TopControlItem {
        id: topControl
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 30

        bookId: wordGamePage.bookId
        category: wordGamePage.category
        allowEdit: wordGamePage.allowEdit
        hasWord: wordGamePage.hasWords
        wordId: bottomMain.wordId
        wordListIndex: bottomMain.wordListIndex
    }

    Connections {
        target: topControl
        function onRemoveSuccess(wordListIndex) {
            wordGamePage.removeListByIndex(wordListIndex)
            bottomMain.nextLevel()
        }
    }

    Component.onCompleted: {
        var list = dbWordsLink.getAllWords(bookId)
        fullWordList = list || []

        if (hasWords) {
            bottomMain.nextLevel()
        } else {
            bottomMain.clearLevel()
        }
    }

    function removeListByIndex(index) {
        if (index < 0 || index >= fullWordList.length) {
            console.warn("Invalid word index:", index)
            return
        }

        var updatedList = fullWordList.slice()
        var lastIndex = updatedList.length - 1

        if (index !== lastIndex) {
           updatedList[index] = updatedList[lastIndex]
        }

        updatedList.pop()
        fullWordList = updatedList
    }

    Label {
        anchors.centerIn: parent
        visible: !wordGamePage.hasWords
        text: "当前词书没有单词"
        color: "#B0B0B0"
        font.family: BasicConfig.defaultFont
        font.pixelSize: 18
    }

    Item {
        id: bottomMain
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.top: topControl.bottom
        visible: wordGamePage.hasWords

        property string targetWord: ""
        property string targetWordTranslate: ""
        property int wordId: -1
        property int wordListIndex: -1

        Connections {
            target: showArea
            function onNextWord() {
                bottomMain.nextLevel()
            }
        }

        function clearLevel() {
            targetWord = ""
            targetWordTranslate = ""
            wordId = -1
            wordListIndex = -1
            showArea.clearTextInput()
        }

        function nextLevel() {
            if (!wordGamePage.hasWords) {
                clearLevel()
                return
            }

            var idx = Math.floor(Math.random() * fullWordList.length)

            targetWord = fullWordList[idx].word
            targetWordTranslate = fullWordList[idx].translate
            wordId = fullWordList[idx].id
            wordListIndex = idx

            showArea.clearTextInput()
        }

        WordTranslateItem {
            id: showTranslate
            height: 100
            width: 300
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: showArea.top

            targetWordTranslate: bottomMain.targetWordTranslate
        }

        WordInputItem {
            id: showArea
            height: 100
            width: 300
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: 140

            targetWord: bottomMain.targetWord
        }
    }
}
