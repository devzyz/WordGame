/********************************************
 *   auther : Zzzyz
 *   time : 2026-06-14
 *   description : 定义天梯赛页面，负责展示竞赛模式入口和跳转到比赛练习流程
*********************************************/
import QtQuick 2.15
import QtQuick.Controls
import QtQuick.Layouts
import "../../commonUI"
import "../../basic"
import "../gamePage"

Item {
    id: competitionItem

    property int pageMode: 0
    property bool loading: false
    property var eventList: []
    property var rankingList: []
    property var ratingInfo: ({ "rating": 0, "totalMatches": 0, "winCount": 0, "bestRank": 0 })
    property int selectedEventId: 0
    property string selectedEventTitle: ""
    property int selectedEventMode: 0
    property int selectedEventWordLimit: 0
    property int selectedEventTimeLimitSeconds: 0
    property bool wordsLoading: false
    property var answerWords: []
    property var answerRecords: []
    property int answerMode: 0
    property int answerIndex: 0
    property int answerEventId: 0
    property string answerEventTitle: ""
    property string answerTargetWord: ""
    property string answerTargetTranslate: ""
    property int answerTargetWordId: 0
    property int answerTimeLimitSeconds: 0
    property int answerRemainingSeconds: 0
    property double answerDeadlineMs: 0
    property double answerStartMs: 0
    property double questionStartMs: 0
    property int answerErrorCount: 0
    property bool submitting: false

    signal duelModeClicked()
    signal ladderModeClicked()

    function openLadderMode() {
        pageMode = 1
        loading = true
        eventList = []
        rankingList = []
        selectedEventId = 0
        selectedEventTitle = ""
        selectedEventMode = 0
        selectedEventWordLimit = 0
        selectedEventTimeLimitSeconds = 0
        wordsLoading = false
        competitionMgr.RequestEvents(0)
        competitionMgr.RequestRating()

        AppRouter.pushBackHandler(function() {
            competitionItem.pageMode = 0
            competitionItem.loading = false
            competitionItem.wordsLoading = false
            competitionItem.resetAnswerState()
        })
    }

    function modeRuleText(eventItem) {
        if (eventItem.mode === 1) {
            return "限定" + eventItem.timeLimitSeconds + "秒，按完成单词数计分"
        }

        return "限定" + eventItem.wordLimit + "词，按完成耗时计分"
    }

    function accuracyText(value) {
        return Math.round(value * 10000) / 100 + "%"
    }

    function resetAnswerState() {
        answerTimer.stop()
        answerWords = []
        answerRecords = []
        answerMode = 0
        answerIndex = 0
        answerEventId = 0
        answerEventTitle = ""
        answerTargetWord = ""
        answerTargetTranslate = ""
        answerTargetWordId = 0
        answerTimeLimitSeconds = 0
        answerRemainingSeconds = 0
        answerDeadlineMs = 0
        answerStartMs = 0
        questionStartMs = 0
        answerErrorCount = 0
        submitting = false
    }

    function startTimeLimitedCompetition(words) {
        var usableWords = words.slice()
        if (usableWords.length === 0) {
            AppToast.show("当前比赛没有可用单词", BasicConfig.failedColor)
            return
        }

        var timeLimit = selectedEventTimeLimitSeconds > 0 ? selectedEventTimeLimitSeconds : 60
        answerWords = usableWords
        answerRecords = []
        answerMode = 1
        answerIndex = 0
        answerEventId = selectedEventId
        answerEventTitle = selectedEventTitle
        answerTimeLimitSeconds = timeLimit
        answerRemainingSeconds = timeLimit
        answerStartMs = Date.now()
        answerDeadlineMs = answerStartMs + timeLimit * 1000
        answerErrorCount = 0
        submitting = false
        pageMode = 2
        loadAnswerWord()
        answerTimer.restart()
    }

    function startFixedWordCompetition(words) {
        var targetCount = selectedEventWordLimit > 0 ? selectedEventWordLimit : 5
        var usableWords = words.slice(0, Math.min(targetCount, words.length))
        if (usableWords.length === 0) {
            AppToast.show("当前比赛没有可用单词", BasicConfig.failedColor)
            return
        }

        answerWords = usableWords
        answerRecords = []
        answerMode = 2
        answerIndex = 0
        answerEventId = selectedEventId
        answerEventTitle = selectedEventTitle
        answerTimeLimitSeconds = 0
        answerRemainingSeconds = 0
        answerDeadlineMs = 0
        answerStartMs = Date.now()
        answerErrorCount = 0
        submitting = false
        pageMode = 2
        loadAnswerWord()
    }

    function loadAnswerWord() {
        if (answerIndex < 0 || answerIndex >= answerWords.length) {
            return
        }

        var currentWord = answerWords[answerIndex]
        answerTargetWord = currentWord.word
        answerTargetTranslate = currentWord.translate
        answerTargetWordId = currentWord.wordId
        questionStartMs = Date.now()
        answerInput.clearTextInput()
    }

    function finishCurrentWord() {
        if (submitting || answerTargetWordId <= 0) {
            return
        }
        if (answerMode === 1 && Date.now() >= answerDeadlineMs) {
            submitAnswerRecord()
            return
        }

        var now = Date.now()
        var records = answerRecords.slice()
        records.push({
                         "wordId": answerTargetWordId,
                         "userAnswer": answerTargetWord,
                         "costMs": Math.max(1, Math.floor(now - questionStartMs)),
                         "sortOrder": answerIndex + 1
                     })
        answerRecords = records
        answerIndex += 1

        if (answerIndex >= answerWords.length) {
            submitAnswerRecord()
            return
        }

        loadAnswerWord()
    }

    function submitAnswerRecord() {
        if (submitting) {
            return
        }

        submitting = true
        answerTimer.stop()
        var durationMs = Math.max(1, Math.floor(Date.now() - answerStartMs))
        if (answerMode === 1 && answerTimeLimitSeconds > 0) {
            durationMs = Math.min(durationMs, answerTimeLimitSeconds * 1000)
        }
        competitionMgr.SubmitRecord(answerEventId, durationMs, answerRecords)
    }

    function updateRemainingTime() {
        if (answerMode !== 1 || answerDeadlineMs <= 0 || submitting) {
            return
        }

        var remaining = Math.ceil((answerDeadlineMs - Date.now()) / 1000)
        answerRemainingSeconds = Math.max(0, remaining)
        if (answerRemainingSeconds <= 0) {
            submitAnswerRecord()
        }
    }

    Timer {
        id: answerTimer
        interval: 250
        repeat: true

        onTriggered: {
            competitionItem.updateRemainingTime()
        }
    }

    Column {
        visible: competitionItem.pageMode === 0
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 24
        spacing: 20

        Grid {
            width: parent.width
            columns: 3
            columnSpacing: 20
            rowSpacing: 20

            ModeSelectItem {
                width: (parent.width - parent.columnSpacing * 2) / 3
                titleText: "双人对战"
                descriptionText: "实时对局"
                source: "qrc:/img/practice/5.jpg"

                onClicked: {
                    competitionItem.duelModeClicked()
                    AppToast.show("双人对战待实现", BasicConfig.successColor)
                }
            }

            ModeSelectItem {
                width: (parent.width - parent.columnSpacing * 2) / 3
                titleText: "天梯赛"
                descriptionText: "排位积分"
                source: "qrc:/img/practice/6.jpg"

                onClicked: {
                    competitionItem.ladderModeClicked()
                    competitionItem.openLadderMode()
                }
            }
        }
    }

    ColumnLayout {
        visible: competitionItem.pageMode === 1
        anchors.fill: parent
        anchors.margins: 24
        spacing: 16

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            MyButton {
                Layout.preferredWidth: 72
                btnText: "返回"
                btnDefColor: "#E0E0E0"
                btnHovColor: "#D0D0D0"
                btnPressColor: "#B0B0B0"

                onPress: {
                    competitionItem.pageMode = 0
                    competitionItem.loading = false
                    competitionItem.resetAnswerState()
                }
            }

            Label {
                Layout.fillWidth: true
                text: "天梯赛"
                color: "#FFFFFF"
                font.family: BasicConfig.defaultFont
                font.pixelSize: 22
                font.bold: true
            }

            MyButton {
                Layout.preferredWidth: 86
                btnText: "刷新"
                btnDefColor: "#D7E8FF"
                btnHovColor: "#C5DCFA"
                btnPressColor: "#AFCBF0"

                onPress: {
                    competitionItem.loading = true
                    competitionMgr.RequestEvents(0)
                    competitionMgr.RequestRating()
                    if (competitionItem.selectedEventId > 0) {
                        competitionMgr.RequestRanking(competitionItem.selectedEventId)
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 78
            radius: 8
            color: "#252A31"
            border.color: "#3D4652"

            RowLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 24

                Label {
                    text: "竞赛分 " + competitionItem.ratingInfo.rating
                    color: "#67C23A"
                    font.family: BasicConfig.defaultFont
                    font.pixelSize: 22
                    font.bold: true
                }

                Label {
                    text: "参赛 " + competitionItem.ratingInfo.totalMatches
                    color: "#D8DEE9"
                    font.family: BasicConfig.defaultFont
                    font.pixelSize: 14
                }

                Label {
                    text: "高排名 " + competitionItem.ratingInfo.winCount
                    color: "#D8DEE9"
                    font.family: BasicConfig.defaultFont
                    font.pixelSize: 14
                }

                Label {
                    Layout.fillWidth: true
                    text: competitionItem.ratingInfo.bestRank > 0 ? "历史最好第" + competitionItem.ratingInfo.bestRank : "暂无历史排名"
                    color: "#D8DEE9"
                    font.family: BasicConfig.defaultFont
                    font.pixelSize: 14
                    horizontalAlignment: Text.AlignRight
                    elide: Text.ElideRight
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 16

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 8
                color: "#22242D"
                border.color: "#3A3D49"

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 10

                    Label {
                        Layout.fillWidth: true
                        text: "比赛列表"
                        color: "#FFFFFF"
                        font.family: BasicConfig.defaultFont
                        font.pixelSize: 18
                        font.bold: true
                    }

                    Label {
                        Layout.fillWidth: true
                        visible: competitionItem.loading
                        text: "加载中"
                        color: "#B0B0B0"
                        font.family: BasicConfig.defaultFont
                        font.pixelSize: 14
                        horizontalAlignment: Text.AlignHCenter
                    }

                    Label {
                        Layout.fillWidth: true
                        visible: !competitionItem.loading && competitionItem.eventList.length === 0
                        text: "暂无比赛"
                        color: "#B0B0B0"
                        font.family: BasicConfig.defaultFont
                        font.pixelSize: 14
                        horizontalAlignment: Text.AlignHCenter
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 10
                        visible: !competitionItem.loading && competitionItem.eventList.length > 0
                        model: competitionItem.eventList

                        delegate: Rectangle {
                            width: ListView.view.width
                            height: 112
                            radius: 8
                            color: modelData.id === competitionItem.selectedEventId ? "#2E3A2F" : "#2B2D36"
                            border.color: modelData.id === competitionItem.selectedEventId ? "#67C23A" : "#444855"

                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 12
                                spacing: 12

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 6

                                    Label {
                                        Layout.fillWidth: true
                                        text: modelData.title
                                        color: "#FFFFFF"
                                        font.family: BasicConfig.defaultFont
                                        font.pixelSize: 16
                                        font.bold: true
                                        elide: Text.ElideRight
                                    }

                                    Label {
                                        Layout.fillWidth: true
                                        text: modelData.modeText + "：" + competitionItem.modeRuleText(modelData)
                                        color: "#C6CAD3"
                                        font.family: BasicConfig.defaultFont
                                        font.pixelSize: 13
                                        elide: Text.ElideRight
                                    }

                                    Label {
                                        Layout.fillWidth: true
                                        text: "基准竞赛分 " + modelData.baseRating
                                        color: "#9AA3AF"
                                        font.family: BasicConfig.defaultFont
                                        font.pixelSize: 12
                                        elide: Text.ElideRight
                                    }
                                }

                                MyButton {
                                    Layout.preferredWidth: 82
                                    enabled: !competitionItem.wordsLoading
                                    opacity: enabled ? 1.0 : 0.65
                                    btnText: competitionItem.wordsLoading && modelData.id === competitionItem.selectedEventId ? "加载" : "开始"
                                    btnDefColor: "#C8E6C9"
                                    btnHovColor: "#A5D6A7"
                                    btnPressColor: "#81C784"

                                    onPress: {
                                        competitionItem.selectedEventId = modelData.id
                                        competitionItem.selectedEventTitle = modelData.title
                                        competitionItem.selectedEventMode = modelData.mode
                                        competitionItem.selectedEventWordLimit = modelData.wordLimit
                                        competitionItem.selectedEventTimeLimitSeconds = modelData.timeLimitSeconds
                                        competitionItem.rankingList = []
                                        competitionItem.wordsLoading = true
                                        competitionMgr.RequestEventWords(modelData.id)
                                        competitionMgr.RequestRanking(modelData.id)
                                    }
                                }
                            }
                        }
                    }
                }
            }

            Rectangle {
                Layout.preferredWidth: 320
                Layout.fillHeight: true
                radius: 8
                color: "#22242D"
                border.color: "#3A3D49"

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 10

                    Label {
                        Layout.fillWidth: true
                        text: competitionItem.selectedEventTitle.length > 0 ? "排行：" + competitionItem.selectedEventTitle : "排行榜"
                        color: "#FFFFFF"
                        font.family: BasicConfig.defaultFont
                        font.pixelSize: 18
                        font.bold: true
                        elide: Text.ElideRight
                    }

                    Label {
                        Layout.fillWidth: true
                        visible: competitionItem.selectedEventId === 0
                        text: "请选择比赛"
                        color: "#B0B0B0"
                        font.family: BasicConfig.defaultFont
                        font.pixelSize: 14
                        horizontalAlignment: Text.AlignHCenter
                    }

                    Label {
                        Layout.fillWidth: true
                        visible: competitionItem.selectedEventId > 0 && competitionItem.rankingList.length === 0
                        text: "暂无排行"
                        color: "#B0B0B0"
                        font.family: BasicConfig.defaultFont
                        font.pixelSize: 14
                        horizontalAlignment: Text.AlignHCenter
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 8
                        visible: competitionItem.rankingList.length > 0
                        model: competitionItem.rankingList

                        delegate: Rectangle {
                            width: ListView.view.width
                            height: 76
                            radius: 8
                            color: "#2B2D36"
                            border.color: "#444855"

                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 10

                                Label {
                                    Layout.preferredWidth: 42
                                    text: "#" + modelData.rankNo
                                    color: "#67C23A"
                                    font.family: BasicConfig.defaultFont
                                    font.pixelSize: 16
                                    font.bold: true
                                }

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 4

                                    Label {
                                        Layout.fillWidth: true
                                        text: modelData.username.length > 0 ? modelData.username : "用户" + modelData.userId
                                        color: "#FFFFFF"
                                        font.family: BasicConfig.defaultFont
                                        font.pixelSize: 14
                                        elide: Text.ElideRight
                                    }

                                    Label {
                                        Layout.fillWidth: true
                                        text: "得分" + modelData.matchScore + "，正确" + modelData.correctCount + "/" + modelData.totalWords
                                        color: "#C6CAD3"
                                        font.family: BasicConfig.defaultFont
                                        font.pixelSize: 12
                                        elide: Text.ElideRight
                                    }
                                }

                                Label {
                                    Layout.preferredWidth: 58
                                    text: competitionItem.accuracyText(modelData.accuracy)
                                    color: "#D8DEE9"
                                    font.family: BasicConfig.defaultFont
                                    font.pixelSize: 12
                                    horizontalAlignment: Text.AlignRight
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    ColumnLayout {
        visible: competitionItem.pageMode === 2
        anchors.fill: parent
        anchors.margins: 24
        spacing: 16

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            MyButton {
                Layout.preferredWidth: 72
                enabled: !competitionItem.submitting
                opacity: enabled ? 1.0 : 0.65
                btnText: "返回"
                btnDefColor: "#E0E0E0"
                btnHovColor: "#D0D0D0"
                btnPressColor: "#B0B0B0"

                onPress: {
                    competitionItem.pageMode = 1
                    competitionItem.resetAnswerState()
                }
            }

            Label {
                Layout.fillWidth: true
                text: competitionItem.answerEventTitle
                color: "#FFFFFF"
                font.family: BasicConfig.defaultFont
                font.pixelSize: 22
                font.bold: true
                elide: Text.ElideRight
            }

            Label {
                text: Math.min(competitionItem.answerIndex + 1, competitionItem.answerWords.length) + "/" + competitionItem.answerWords.length
                color: "#67C23A"
                font.family: BasicConfig.defaultFont
                font.pixelSize: 18
                font.bold: true
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 54
            radius: 8
            color: "#252A31"
            border.color: "#3D4652"

            RowLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 18

                Label {
                    text: competitionItem.answerMode === 1 ? "限时数量" : "定量耗时"
                    color: "#FFFFFF"
                    font.family: BasicConfig.defaultFont
                    font.pixelSize: 15
                    font.bold: true
                }

                Label {
                    visible: competitionItem.answerMode === 1
                    text: "剩余 " + competitionItem.answerRemainingSeconds + " 秒"
                    color: "#67C23A"
                    font.family: BasicConfig.defaultFont
                    font.pixelSize: 14
                    font.bold: true
                }

                Label {
                    text: "错误输入 " + competitionItem.answerErrorCount
                    color: "#D8DEE9"
                    font.family: BasicConfig.defaultFont
                    font.pixelSize: 14
                }

                Label {
                    Layout.fillWidth: true
                    text: competitionItem.submitting ? "提交中" : (competitionItem.answerMode === 1 ? "在限时内尽可能完成更多单词" : "完成全部单词后提交成绩")
                    color: "#9AA3AF"
                    font.family: BasicConfig.defaultFont
                    font.pixelSize: 14
                    horizontalAlignment: Text.AlignRight
                    elide: Text.ElideRight
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            WordTranslateItem {
                id: answerTranslate
                height: 100
                width: 360
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: answerInput.top

                targetWordTranslate: competitionItem.answerTargetTranslate
            }

            WordInputItem {
                id: answerInput
                height: 100
                width: 360
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: parent.top
                anchors.topMargin: 140

                targetWord: competitionItem.answerTargetWord

                onNextWord: {
                    competitionItem.finishCurrentWord()
                }

                onErrorOccurred: {
                    competitionItem.answerErrorCount += 1
                }
            }
        }
    }

    Connections {
        target: competitionMgr

        function onSig_competition_events_loaded(events) {
            competitionItem.eventList = events
            competitionItem.loading = false
        }

        function onSig_competition_words_loaded(eventId, words) {
            if (eventId !== competitionItem.selectedEventId) {
                return
            }

            competitionItem.wordsLoading = false
            if (competitionItem.selectedEventMode === 1) {
                competitionItem.startTimeLimitedCompetition(words)
                return
            }
            if (competitionItem.selectedEventMode === 2) {
                competitionItem.startFixedWordCompetition(words)
                return
            }

            AppToast.show("当前比赛模式暂不支持", BasicConfig.failedColor)
        }

        function onSig_competition_ranking_loaded(eventId, records) {
            if (eventId !== competitionItem.selectedEventId) {
                return
            }

            competitionItem.rankingList = records
        }

        function onSig_competition_rating_loaded(rating) {
            competitionItem.ratingInfo = rating
        }

        function onSig_competition_record_submitted(record, rating) {
            competitionItem.ratingInfo = rating
            competitionItem.pageMode = 1
            competitionItem.submitting = false
            AppToast.show("成绩已提交，竞赛分变化：" + record.ratingDelta, BasicConfig.successColor)
            if (competitionItem.selectedEventId > 0) {
                competitionMgr.RequestRanking(competitionItem.selectedEventId)
            }
            competitionItem.resetAnswerState()
        }

        function onSig_competitionmgr_error(message) {
            competitionItem.loading = false
            competitionItem.wordsLoading = false
            competitionItem.submitting = false
            AppToast.show(message, BasicConfig.failedColor)
        }
    }

    Connections {
        target: httpMgr

        function onSig_http_error(message) {
            if (competitionItem.pageMode === 1) {
                competitionItem.loading = false
            }
        }
    }
}
