/********************************************
 *   auther : Zzzyz
 *   time : 2026-06-14
 *   description : 定义词书导入弹窗，用于展示官方词书列表和导入操作
*********************************************/
import QtQuick 2.15
import QtQuick.Controls
import QtQuick.Layouts
import "../../../basic"
import "../../../commonUI"

Popup {
    id: root

    width: 560
    height: 420
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape
    anchors.centerIn: Overlay.overlay

    // 0 表示导入方式选择页，1 表示官方词书列表页。
    property int viewMode: 0
    // 只覆盖官方词书列表请求期间的弹窗加载态。
    property bool loading: false
    // BookMgr.sig_official_books_loaded 返回的 QML 展示列表。
    property var officialBookList: []
    // 当前正在同步的官方词书 ID。BookMgr 进度信号不带 ID，因此由点击导入时记录。
    property int syncingServerBookId: 0
    property bool syncingBook: syncingServerBookId > 0
    // 单本词书同步进度，由 BookMgr.sig_book_sync_progress 驱动。
    property int syncLoaded: 0
    property int syncTotal: 0

    function resetSyncState() {
        syncingServerBookId = 0
        syncLoaded = 0
        syncTotal = 0
    }

    function syncProgressFor(serverBookId) {
        if (syncingServerBookId !== serverBookId || syncTotal <= 0) {
            return 0
        }

        return syncLoaded / syncTotal
    }

    function openChooser() {
        // 每次打开弹窗都回到初始选择页，避免沿用上一次请求或同步的残留状态。
        viewMode = 0
        loading = false
        officialBookList = []
        resetSyncState()
        open()
    }

    background: Rectangle {
        color: "#FFFFFF"
        radius: 8
        border.color: "#E0E0E0"
        border.width: 1
    }

    // 弹窗内置的item
    contentItem: Item {
        anchors.fill: parent

        // 一个列布局，上面是顶部的选择菜单栏，下面是对应的选择模式，包括导入自定义文档或者是导入官方词书
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 22
            spacing: 16

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                // 当进入官方词书列表后，可以选择返回
                MyButton {
                    visible: root.viewMode === 1
                    Layout.preferredWidth: 70
                    btnText: "返回"
                    btnDefColor: "#E0E0E0"
                    btnHovColor: "#D0D0D0"
                    btnPressColor: "#B0B0B0"

                    onPress: {
                        root.viewMode = 0
                    }
                }

                // 有两种状态，第一种是现在正在添加词库，第二种是已经切换到了官方词书列表
                Label {
                    Layout.fillWidth: true
                    text: root.viewMode === 0 ? "添加词库" : "官方词书"
                    color: "#333333"
                    font.family: BasicConfig.defaultFont
                    font.pixelSize: 20
                    font.bold: true
                    horizontalAlignment: root.viewMode === 0 ? Text.AlignLeft : Text.AlignHCenter
                }

                // 关闭按钮
                MyButton {
                    Layout.preferredWidth: 70
                    btnText: "关闭"
                    btnDefColor: "#E0E0E0"
                    btnHovColor: "#D0D0D0"
                    btnPressColor: "#B0B0B0"

                    onPress: {
                        root.close()
                    }
                }
            }

            // 这是下面的两种类型的导入框
            RowLayout {
                visible: root.viewMode === 0
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 16

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 8
                    color: customMouse.containsMouse ? "#F3F4F6" : "#F8F8FA"
                    border.color: "#E0E0E0"

                    Column {
                        anchors.centerIn: parent
                        spacing: 12

                        Label {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: "导入自定义文档"
                            color: "#333333"
                            font.family: BasicConfig.defaultFont
                            font.pixelSize: 18
                            font.bold: true
                        }

                        Label {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: "暂未支持"
                            color: "#888888"
                            font.family: BasicConfig.defaultFont
                            font.pixelSize: 13
                        }
                    }

                    MouseArea {
                        id: customMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor

                        onClicked: {
                            AppToast.show("自定义文档导入暂未支持", BasicConfig.failedColor)
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 8
                    color: officialMouse.containsMouse ? "#EEF7F0" : "#F6FBF7"
                    border.color: "#C8E6C9"

                    Column {
                        anchors.centerIn: parent
                        spacing: 12

                        Label {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: "导入官方词书"
                            color: "#2E7D32"
                            font.family: BasicConfig.defaultFont
                            font.pixelSize: 18
                            font.bold: true
                        }

                        Label {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: "从服务器同步"
                            color: "#5F7F63"
                            font.family: BasicConfig.defaultFont
                            font.pixelSize: 13
                        }
                    }

                    // 进入官方词书后，拉取所有的官方词书列表
                    MouseArea {
                        id: officialMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor

                        onClicked: {
                            // 进入官方词书列表页后立即拉取 /api/v1/book/list。
                            root.viewMode = 1
                            root.loading = true
                            bookMgr.RequestOfficialBooks()
                        }
                    }
                }
            }

            Item {
                visible: root.viewMode === 1
                Layout.fillWidth: true
                Layout.fillHeight: true

                Label {
                    anchors.centerIn: parent
                    visible: root.loading
                    text: "加载中"
                    color: "#777777"
                    font.family: BasicConfig.defaultFont
                    font.pixelSize: 16
                }

                Label {
                    anchors.centerIn: parent
                    visible: !root.loading && root.officialBookList.length === 0
                    text: "暂无官方词书"
                    color: "#777777"
                    font.family: BasicConfig.defaultFont
                    font.pixelSize: 16
                }

                // 显示所有的官方词书列表
                ListView {
                    anchors.fill: parent
                    clip: true
                    spacing: 10
                    visible: !root.loading && root.officialBookList.length > 0
                    model: root.officialBookList

                    // 每个 modelData 是 BookMgr.buildOfficialBookItem 组合出的展示项。
                    // 导入弹窗只区分“导入”和“已导入”，更新入口放在本地词书卡片上。
                    delegate: Rectangle {
                        property bool currentSyncing: root.syncingServerBookId === modelData.serverBookId

                        width: ListView.view.width
                        height: 86
                        radius: 8
                        color: "#F8F8FA"
                        border.color: "#E0E0E0"

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 12

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2

                                Label {
                                    Layout.fillWidth: true
                                    text: modelData.title
                                    color: "#333333"
                                    font.family: BasicConfig.defaultFont
                                    font.pixelSize: 16
                                    font.bold: true
                                    elide: Text.ElideRight
                                }

                                Label {
                                    Layout.fillWidth: true
                                    text: modelData.description
                                    color: "#666666"
                                    font.family: BasicConfig.defaultFont
                                    font.pixelSize: 12
                                    elide: Text.ElideRight
                                }

                                Item {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 7
                                    opacity: currentSyncing ? 1 : 0

                                    SyncProgressBar {
                                        anchors.fill: parent
                                        value: root.syncProgressFor(modelData.serverBookId)
                                    }
                                }

                                Label {
                                    Layout.fillWidth: true
                                    text: "版本" + modelData.version + "，单词数" + modelData.wordCount
                                    color: "#888888"
                                    font.family: BasicConfig.defaultFont
                                    font.pixelSize: 12
                                    elide: Text.ElideRight
                                }
                            }

                            MyButton {
                                Layout.preferredWidth: 86
                                enabled: modelData.canImport && !root.loading && !root.syncingBook
                                opacity: enabled ? 1.0 : 0.55
                                btnText: currentSyncing ? "导入中" : modelData.actionText
                                btnDefColor: modelData.canImport ? "#C8E6C9" : "#E0E0E0"
                                btnHovColor: modelData.canImport ? "#A5D6A7" : "#D0D0D0"
                                btnPressColor: modelData.canImport ? "#81C784" : "#B0B0B0"

                                onPress: {
                                    // 开始单本官方词书同步：先请求 /book/info，再由 BookMgr 自动分页请求 /book/all_words。
                                    root.syncingServerBookId = modelData.serverBookId
                                    root.syncLoaded = 0
                                    root.syncTotal = modelData.wordCount
                                    bookMgr.SyncOfficialBook(modelData.serverBookId)
                                }
                            }
                        }
                    }
                }
            }

        }
    }

    Connections {
        target: bookMgr

        function onSig_official_books_loaded(books) {
            // 官方词书列表加载完成后替换整个列表；弹窗不做增量合并。
            root.officialBookList = books
            root.loading = false
        }

        function onSig_book_sync_progress(loaded, total) {
            // 同步进度可能被多页 /book/all_words 回包连续触发。
            if (root.syncingServerBookId <= 0) {
                return
            }

            root.syncLoaded = loaded
            root.syncTotal = total
        }

        function onSig_book_sync_success() {
            // 这里只负责弹窗提示；练习页会监听同一信号并刷新本地词书列表。
            root.resetSyncState()
            root.loading = root.viewMode === 1
            bookMgr.RequestOfficialBooks()
            AppToast.show("词书同步完成", BasicConfig.successColor)
        }

        function onSig_bookmgr_error(message) {
            // BookMgr 已经处理网络/登录/回包格式错误，这里只恢复 UI 状态并提示。
            root.loading = false
            root.resetSyncState()
            AppToast.show(message, BasicConfig.failedColor)
        }
    }

    Connections {
        target: httpMgr

        function onSig_http_error(message) {
            root.loading = false
            root.resetSyncState()
        }
    }
}
