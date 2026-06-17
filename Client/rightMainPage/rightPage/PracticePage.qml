/********************************************
 *   auther : Zzzyz
 *   time : 2026-06-14
 *   description : 定义练习页面，负责展示练习模式、词书选择和导入入口
*********************************************/
import QtQuick 2.15
import QtQuick.Effects
import QtQuick.Controls
import "../../commonUI"
import "../../basic"
import "./practiceChildrenQml"

Item {
    id: practiceItem

    // 当前练习页展示的本地词书列表，数据来自 BooksManager.getAllBooks。
    property var fullBookList: []
    // 服务端官方词书最新版本映射，key 为 serverBookId，value 为 version。
    property var officialBookVersionMap: ({})
    // 当前列表里是否存在可删除词书，用于决定右上角删除入口是否出现。
    property bool hasDeletableBooks: false
    // 记录本轮进入词书选择页后是否已经读过本地库，避免重复读取。
    property bool isQuery: false
    // 0 为练习模式选择，1 为词书选择。
    property int pageMode: 0
    // 删除确认框使用的临时词书信息。
    property int pendingDeleteBookId: -1
    property string pendingDeleteBookTitle: ""

    signal rememberModeClicked()
    signal dictationModeClicked()
    signal spellingModeClicked()
    signal oneMinuteCountModeClicked()
    signal sixtyWordsTimeModeClicked()

    function refreshBooks() {
        // 只读取本地 SQLite，不触发 BookMgr HTTP 请求。
        var list = dbBooksLink.getAllBooks()
        fullBookList = list
        isQuery = true

        var deletable = false
        for (var i = 0; i < list.length; ++i) {
            if (isBookDeletable(list[i])) {
                deletable = true
                break
            }
        }
        hasDeletableBooks = deletable
        if (!hasDeletableBooks && practiceGrid.wordBankDeleteIsShow) {
            practiceGrid.wordBankDeleteIsShow = false
        }
    }

    function isOfficialBook(book) {
        return book.serverBookId > 0 && book.sourceType !== 1
    }

    function isBookDeletable(book) {
        return book.isSystem !== 1 && book.allowDelete === 1
    }

    function latestVersionFor(book) {
        if (!isOfficialBook(book)) {
            return book.version
        }

        var latest = officialBookVersionMap[String(book.serverBookId)]
        if (latest === undefined || latest === null) {
            return book.version
        }

        return Number(latest)
    }

    function hasBookUpdate(book) {
        return isOfficialBook(book)
               && book.allowUpdate === 1
               && latestVersionFor(book) > book.version
    }

    function refreshOfficialBookVersions() {
        if (bookMgr.HasLogin()) {
            bookMgr.RequestOfficialBooks()
        }
    }

    function openRememberMode() {
        // 进入背单词模式后才加载词书列表，首页模式选择不预读词书。
        pageMode = 1
        if (!isQuery) {
            refreshBooks()
        }
        refreshOfficialBookVersions()

        // 返回模式选择页时退出删除态，避免下次进入仍显示删除按钮。
        AppRouter.pushBackHandler(function() {
            practiceItem.pageMode = 0
            practiceGrid.wordBankDeleteIsShow = false
        })
    }

    Column {
        visible: practiceItem.pageMode === 0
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
                titleText: "背单词模式"
                descriptionText: "词书练习"
                source: "qrc:/img/practice/1.jpg"

                onClicked: {
                    practiceItem.rememberModeClicked()
                    practiceItem.openRememberMode()
                }
            }

            ModeSelectItem {
                width: (parent.width - parent.columnSpacing * 2) / 3
                titleText: "默写模式"
                descriptionText: "默写练习"
                source: "qrc:/img/practice/2.jpg"

                onClicked: {
                    practiceItem.dictationModeClicked()
                    AppToast.show("默写模式待实现", BasicConfig.successColor)
                }
            }

            ModeSelectItem {
                width: (parent.width - parent.columnSpacing * 2) / 3
                titleText: "拼写模式"
                descriptionText: "拼写练习"
                source: "qrc:/img/practice/3.jpg"

                onClicked: {
                    practiceItem.spellingModeClicked()
                    AppToast.show("拼写模式待实现", BasicConfig.successColor)
                }
            }

            ModeSelectItem {
                width: (parent.width - parent.columnSpacing * 2) / 3
                titleText: "一分钟单词数"
                descriptionText: "本地限时练习"
                source: "qrc:/img/practice/4.jpg"

                onClicked: {
                    practiceItem.oneMinuteCountModeClicked()
                    AppToast.show("一分钟单词数模式待实现", BasicConfig.successColor)
                }
            }

            ModeSelectItem {
                width: (parent.width - parent.columnSpacing * 2) / 3
                titleText: "60个单词完成时间"
                descriptionText: "本地定量练习"
                source: "qrc:/img/practice/5.jpg"

                onClicked: {
                    practiceItem.sixtyWordsTimeModeClicked()
                    AppToast.show("60个单词完成时间模式待实现", BasicConfig.successColor)
                }
            }
        }
    }

    TopMenuItem {
        id: topMenuItem
        visible: practiceItem.pageMode === 1 && practiceItem.hasDeletableBooks
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 30

        wordBankDeleteIsShow: practiceGrid.wordBankDeleteIsShow
    }

    Connections {
        target: topMenuItem
        function onRemoveImgSignal() {
            if (practiceItem.hasDeletableBooks) {
                practiceGrid.wordBankDeleteIsShow = !practiceGrid.wordBankDeleteIsShow
            }
        }
    }

    Flickable {
        id: practiceFlick
        visible: practiceItem.pageMode === 1
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: topMenuItem.bottom
        anchors.bottom: parent.bottom
        clip: true
        contentWidth: width
        contentHeight: practiceGrid.height + 40

        Grid {
            id: practiceGrid
            columns: 3
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.leftMargin: 20
            anchors.rightMargin: 20
            anchors.topMargin: 20
            columnSpacing: 20
            rowSpacing: 20

            property bool wordBankDeleteIsShow: false

            Repeater {
                model: fullBookList

                // MyWordBank 只接收本地词书字段；官方导入/同步入口由 AddBooksItem 承担。
                delegate: MyWordBank {
                    property string coverSource: "qrc:/img/practice/" + (Math.floor(Math.random() * 6) + 1) + ".jpg"
                    property bool bookCanDelete: practiceItem.isBookDeletable(modelData)
                    property int latestBookVersion: practiceItem.latestVersionFor(modelData)

                    bookId: modelData.id
                    serverBookId: modelData.serverBookId
                    sourceType: modelData.sourceType
                    source: coverSource
                    bookTitle: modelData.title
                    bookDescription: modelData.description
                    bookVersion: modelData.version
                    latestVersion: latestBookVersion
                    allowUpdate: modelData.allowUpdate === 1
                    deleteIsShow: practiceGrid.wordBankDeleteIsShow && bookCanDelete
                    isDeleteStatus: practiceGrid.wordBankDeleteIsShow

                    onClicked: {
                        // 点击词书卡片只打开本地练习页，不访问服务端。
                        AppRouter.openWordGamePage(modelData.id, modelData.category, 0)
                    }

                    onDeleteClicked: function(bookId) {
                        // 先记录待删除词书，等用户在确认框中确认后再真正删除。
                        practiceItem.pendingDeleteBookId = bookId
                        practiceItem.pendingDeleteBookTitle = modelData.title
                        deleteBookDialog.open()
                    }

                    onUpdateClicked: function(serverBookId) {
                        if (serverBookId > 0) {
                            bookMgr.SyncOfficialBook(serverBookId)
                        }
                    }
                }
            }

            // 添加词库
            AddBooksItem {
                id: addBooksItem
                width: 226
                height: 140

                wordBankDeleteIsShow: practiceGrid.wordBankDeleteIsShow

                onClicked: {
                    // 打开导入弹窗；真正的官方词书列表请求在弹窗内点击“导入官方词书”后触发。
                    bookImportPopup.openChooser()
                }
            }
        }
    }

    Label {
        anchors.centerIn: parent
        visible: practiceItem.pageMode === 1 && practiceItem.isQuery && fullBookList.length === 0
        text: "暂无词书"
        color: "#B0B0B0"
        font.family: BasicConfig.defaultFont
        font.pixelSize: 18
    }

    BookImportPopup {
        id: bookImportPopup
    }

    MyDialog {
        id: deleteBookDialog
        titleText: "删除词书"
        messageText: "确认删除“" + practiceItem.pendingDeleteBookTitle + "”吗？"
        cancelIsShow: true
        confirmIsShow: true

        onConfirmed: {
            // 删除流程先软删除本地词书；如果本地记录有关联的服务端词书 ID，再通知服务端解绑。
            if (dbBooksLink.deleteBookById(practiceItem.pendingDeleteBookId)) {
                var deletedServerBookId = dbBooksLink.takeLastDeletedServerBookId()
                if (deletedServerBookId > 0) {
                    bookMgr.UnbindOfficialBook(deletedServerBookId)
                }

                AppToast.show("删除成功", BasicConfig.successColor)
                practiceItem.refreshBooks()
            } else {
                AppToast.show("删除失败，词书不存在或不允许删除", BasicConfig.failedColor)
            }
            practiceItem.pendingDeleteBookId = -1
            practiceItem.pendingDeleteBookTitle = ""
        }

        onCancelled: {
            practiceItem.pendingDeleteBookId = -1
            practiceItem.pendingDeleteBookTitle = ""
        }
    }

    Connections {
        target: bookMgr

        function onSig_book_sync_success() {
            // 手动导入/更新官方词书成功后，刷新本地词书卡片。
            practiceItem.refreshBooks()
            practiceItem.refreshOfficialBookVersions()
        }

        function onSig_local_books_changed() {
            // BookMgr 可能在同步完成或登录态切换时通知本地词书变化；只在词书页可见时刷新。
            if (practiceItem.pageMode === 1) {
                practiceItem.refreshBooks()
                practiceItem.refreshOfficialBookVersions()
            }
        }

        function onSig_official_books_loaded(books) {
            var versionMap = {}
            for (var i = 0; i < books.length; ++i) {
                versionMap[String(books[i].serverBookId)] = books[i].version
            }
            practiceItem.officialBookVersionMap = versionMap
        }
    }
}
