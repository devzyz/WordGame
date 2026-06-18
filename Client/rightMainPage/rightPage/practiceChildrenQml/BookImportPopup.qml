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

// 词书导入弹窗，负责官方词书列表展示和单本词书导入。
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

    // 重置当前单本词书同步状态。
    function resetSyncState() {
        syncingServerBookId = 0
        syncLoaded = 0
        syncTotal = 0
    }

    // 计算指定官方词书的同步进度。
    function syncProgressFor(serverBookId) {
        if (syncingServerBookId !== serverBookId || syncTotal <= 0) {
            return 0
        }

        return syncLoaded / syncTotal
    }

    // 打开导入方式选择页并清理上一次弹窗状态。
    function openChooser() {
        // 每次打开弹窗都回到初始选择页，避免沿用上一次请求或同步的残留状态。
        viewMode = 0
        loading = false
        officialBookList = []
        resetSyncState()
        open()
    }

    // 弹窗白色背景和边框。
    background: Rectangle {
        color: "#FFFFFF"
        radius: 8
        border.color: "#E0E0E0"
        border.width: 1
    }

    // 弹窗内置的item
    // 弹窗内容根容器。
    contentItem: Item {
        anchors.fill: parent

        // 弹窗主布局，上方标题栏，下方显示导入方式或官方词书列表。
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 22
            spacing: 16

            // 弹窗标题栏和左右操作按钮。
            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                // 当进入官方词书列表后，可以选择返回
                // 官方词书列表页的返回按钮。
                MyButton {
                    visible: root.viewMode === 1
                    Layout.preferredWidth: 70
                    btnText: "返回"
                    btnDefColor: "#E0E0E0"
                    btnHovColor: "#D0D0D0"
                    btnPressColor: "#B0B0B0"

                    // 返回导入方式选择页。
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
                // 弹窗关闭按钮。
                MyButton {
                    Layout.preferredWidth: 70
                    btnText: "关闭"
                    btnDefColor: "#E0E0E0"
                    btnHovColor: "#D0D0D0"
                    btnPressColor: "#B0B0B0"

                    // 关闭导入弹窗。
                    onPress: {
                        root.close()
                    }
                }
            }

            // 这是下面的两种类型的导入框
            // 导入方式选择区域。
            RowLayout {
                visible: root.viewMode === 0
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 16

                // 自定义文档导入卡片。
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 8
                    color: customMouse.containsMouse ? "#F3F4F6" : "#F8F8FA"
                    border.color: "#E0E0E0"

                    // 自定义文档导入卡片文案布局。
                    Column {
                        anchors.centerIn: parent
                        spacing: 12

                        // 自定义文档导入标题。
                        Label {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: "导入自定义文档"
                            color: "#333333"
                            font.family: BasicConfig.defaultFont
                            font.pixelSize: 18
                            font.bold: true
                        }

                        // 自定义文档导入状态说明。
                        Label {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: "暂未支持"
                            color: "#888888"
                            font.family: BasicConfig.defaultFont
                            font.pixelSize: 13
                        }
                    }

                    // 自定义文档导入点击区域。
                    MouseArea {
                        id: customMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor

                        // 点击后提示自定义文档导入暂未支持。
                        onClicked: {
                            AppToast.show("自定义文档导入暂未支持", BasicConfig.failedColor)
                        }
                    }
                }

                // 官方词书导入卡片。
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 8
                    color: officialMouse.containsMouse ? "#EEF7F0" : "#F6FBF7"
                    border.color: "#C8E6C9"

                    // 官方词书导入卡片文案布局。
                    Column {
                        anchors.centerIn: parent
                        spacing: 12

                        // 官方词书导入标题。
                        Label {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: "导入官方词书"
                            color: "#2E7D32"
                            font.family: BasicConfig.defaultFont
                            font.pixelSize: 18
                            font.bold: true
                        }

                        // 官方词书导入说明。
                        Label {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: "从服务器同步"
                            color: "#5F7F63"
                            font.family: BasicConfig.defaultFont
                            font.pixelSize: 13
                        }
                    }

                    // 进入官方词书后，拉取所有的官方词书列表
                    // 官方词书导入点击区域。
                    MouseArea {
                        id: officialMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor

                        // 点击后进入官方词书列表并请求 /book/list。
                        onClicked: {
                            // 进入官方词书列表页后立即拉取 /api/v1/book/list。
                            root.viewMode = 1
                            root.loading = true
                            bookMgr.RequestOfficialBooks()
                        }
                    }
                }
            }

            // 官方词书列表页容器。
            Item {
                visible: root.viewMode === 1
                Layout.fillWidth: true
                Layout.fillHeight: true

                // 官方词书列表加载中提示。
                Label {
                    anchors.centerIn: parent
                    visible: root.loading
                    text: "加载中"
                    color: "#777777"
                    font.family: BasicConfig.defaultFont
                    font.pixelSize: 16
                }

                // 官方词书列表为空时的提示。
                Label {
                    anchors.centerIn: parent
                    visible: !root.loading && root.officialBookList.length === 0
                    text: "暂无官方词书"
                    color: "#777777"
                    font.family: BasicConfig.defaultFont
                    font.pixelSize: 16
                }

                // 显示所有的官方词书列表
                // 官方词书列表。
                ListView {
                    anchors.fill: parent
                    clip: true
                    spacing: 10
                    visible: !root.loading && root.officialBookList.length > 0
                    model: root.officialBookList

                    // 每个 modelData 是 BookMgr.buildOfficialBookItem 组合出的展示项。
                    // 导入弹窗只区分“导入”和“已导入”，更新入口放在本地词书卡片上。
                    // 单个官方词书列表项。
                    delegate: Rectangle {
                        property bool currentSyncing: root.syncingServerBookId === modelData.serverBookId

                        width: ListView.view.width
                        height: 86
                        radius: 8
                        color: "#F8F8FA"
                        border.color: "#E0E0E0"

                        // 词书信息和导入按钮横向布局。
                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 12

                            // 官方词书标题、描述、进度和版本信息布局。
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2

                                // 官方词书标题。
                                // 官方词书描述。
                                Label {
                                    Layout.fillWidth: true
                                    text: modelData.title
                                    color: "#333333"
                                    font.family: BasicConfig.defaultFont
                                    font.pixelSize: 16
                                    font.bold: true
                                    elide: Text.ElideRight
                                }

                                // 官方词书描述。
                                Label {
                                    Layout.fillWidth: true
                                    text: modelData.description
                                    color: "#666666"
                                    font.family: BasicConfig.defaultFont
                                    font.pixelSize: 12
                                    elide: Text.ElideRight
                                }

                                // 当前词书同步进度条容器。
                                Item {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 7
                                    opacity: currentSyncing ? 1 : 0

                                    // 当前词书同步进度条。
                                    SyncProgressBar {
                                        anchors.fill: parent
                                        value: root.syncProgressFor(modelData.serverBookId)
                                    }
                                }

                                // 官方词书描述。
                                // 官方词书版本和单词数量信息。
                                Label {
                                    Layout.fillWidth: true
                                    text: "版本" + modelData.version + "，单词数" + modelData.wordCount
                                    color: "#888888"
                                    font.family: BasicConfig.defaultFont
                                    font.pixelSize: 12
                                    elide: Text.ElideRight
                                }
                            }

                            // 导入或已导入状态按钮。
                            MyButton {
                                Layout.preferredWidth: 86
                                enabled: modelData.canImport && !root.loading && !root.syncingBook
                                opacity: enabled ? 1.0 : 0.55
                                btnText: currentSyncing ? "导入中" : modelData.actionText
                                btnDefColor: modelData.canImport ? "#C8E6C9" : "#E0E0E0"
                                btnHovColor: modelData.canImport ? "#A5D6A7" : "#D0D0D0"
                                btnPressColor: modelData.canImport ? "#81C784" : "#B0B0B0"

                                // 点击导入后启动单本官方词书同步。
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

    // 监听 BookMgr 官方词书列表和同步结果信号。
    Connections {
        target: bookMgr

        // 官方词书列表加载完成后刷新弹窗列表。
        function onSig_official_books_loaded(books) {
            // 官方词书列表加载完成后替换整个列表；弹窗不做增量合并。
            root.officialBookList = books
            root.loading = false
        }

        // 同步进度更新后刷新当前导入项进度条。
        function onSig_book_sync_progress(loaded, total) {
            // 同步进度可能被多页 /book/all_words 回包连续触发。
            if (root.syncingServerBookId <= 0) {
                return
            }

            root.syncLoaded = loaded
            root.syncTotal = total
        }

        // 单本官方词书同步成功后重置状态并刷新官方列表。
        function onSig_book_sync_success() {
            // 这里只负责弹窗提示；练习页会监听同一信号并刷新本地词书列表。
            root.resetSyncState()
            root.loading = root.viewMode === 1
            bookMgr.RequestOfficialBooks()
            AppToast.show("词书同步完成", BasicConfig.successColor)
        }

        // BookMgr 业务错误后恢复弹窗状态并提示。
        function onSig_bookmgr_error(message) {
            // BookMgr 已经处理网络/登录/回包格式错误，这里只恢复 UI 状态并提示。
            root.loading = false
            root.resetSyncState()
            AppToast.show(message, BasicConfig.failedColor)
        }
    }

    // 监听全局 HTTP 错误以清理弹窗 loading 状态。
    Connections {
        target: httpMgr

        // HTTP 层失败时停止弹窗加载和同步状态。
        function onSig_http_error(message) {
            root.loading = false
            root.resetSyncState()
        }
    }
}
