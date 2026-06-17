import QtQuick 2.15
import QtQuick.Controls
import "../basic"
import "./childrenQml"

Rectangle {
    id: bottomShowWordItem
    clip: true

    property var fullWordList: []
    property int currentIndex: 0
    property bool isFirst: true
    readonly property bool hasWords: fullWordList.length > 0

    Component.onCompleted: {
        var list = dbWordsLink.getAllAutoShowWords(BasicConfig.autoBookId)
        fullWordList = list || []
        currentIndex = hasWords ? Math.floor(Math.random() * fullWordList.length) : 0
    }

    function wordAt(index) {
        if (!hasWords) {
            return { "word": "", "translate": "" }
        }

        return fullWordList[index % fullWordList.length]
    }

    Item {
        id: autoShowWordItem
        height: 30
        width: 600
        anchors.centerIn: parent
        visible: bottomShowWordItem.hasWords

        property int firstIndex: currentIndex
        property int secondIndex: bottomShowWordItem.hasWords ? (currentIndex + 1) % fullWordList.length : 0

        WordShowItem {
            id: first
            wordText: bottomShowWordItem.wordAt(autoShowWordItem.firstIndex).word
            translateText: bottomShowWordItem.wordAt(autoShowWordItem.firstIndex).translate
        }

        WordShowItem {
            id: second
            y: 50
            wordText: bottomShowWordItem.wordAt(autoShowWordItem.secondIndex).word
            translateText: bottomShowWordItem.wordAt(autoShowWordItem.secondIndex).translate
        }
    }

    Label {
        anchors.centerIn: parent
        visible: !bottomShowWordItem.hasWords
        text: "暂无轮播单词"
        color: "#B0B0B0"
        font.family: BasicConfig.defaultFont
        font.pixelSize: 14
    }

    function reFresh() {
        if (fullWordList.length <= 1) {
            return
        }

        if (bottomShowWordItem.isFirst) {
            first.y = 50
            autoShowWordItem.firstIndex = (autoShowWordItem.secondIndex + 1) % fullWordList.length
        } else {
            second.y = 50
            autoShowWordItem.secondIndex = (autoShowWordItem.firstIndex + 1) % fullWordList.length
        }

        bottomShowWordItem.isFirst = !bottomShowWordItem.isFirst
    }

    Timer {
        id: timer
        interval: 3000
        repeat: true
        running: BasicConfig.isRunning && fullWordList.length > 1
        onTriggered: {
            ani.start()
        }
    }

    ParallelAnimation {
        id: ani

        NumberAnimation {
            target: first
            property: "y"
            to: isFirst ? -50 : 0
            duration: 500
            easing.type: Easing.OutQuad
        }

        NumberAnimation {
            target: first
            property: "opacity"
            to: isFirst ? 0 : 1
            duration: 500
        }

        NumberAnimation {
            target: second
            property: "y"
            to: isFirst ? 0 : -50
            duration: 500
            easing.type: Easing.OutQuad
        }

        NumberAnimation {
            target: second
            property: "opacity"
            to: isFirst ? 1 : 0
            duration: 500
        }

        onFinished: {
            bottomShowWordItem.reFresh()
        }
    }
}
