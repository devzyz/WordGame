#include "bookmgr.h"

#include "../network/httpmgr.h"
#include "../user/usermgr.h"
#include "../utils/const.h"

#include <QJsonArray>
#include <QJsonValue>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariantMap>

namespace {
const char *kBook_List = "/api/v1/book/list";
const char *kBook_UserBooks = "/api/v1/book/user_books";
const char *kBook_Bind = "/api/v1/book/bind";
const char *kBook_Unbind = "/api/v1/book/unbind";
// 用户单词级变更暂时不启用，后续恢复上传逻辑时再使用该接口
// const char *kBook_UploadChanges = "/api/v1/book/upload_changes";
const char *kBook_Info = "/api/v1/book/info";
const char *kBook_AllWords = "/api/v1/book/all_words";
constexpr int kBookListLimit = 100;
constexpr int kWordSyncLimit = 1000;
// constexpr int kUploadChangesLimit = 200;
const QString kInvalidBookListResponseError = QStringLiteral("官方词书列表回包格式错误");
const QString kInvalidBookInfoResponseError = QStringLiteral("官方词书信息回包格式错误");
const QString kLoginRequiredError = QStringLiteral("请先登录");
const QString kDatabaseError = QStringLiteral("本地数据库写入失败");
const QString kInvalidUserBooksResponseError = QStringLiteral("用户词书同步列表回包格式错误");
}

/*
 * BookMgr初始化官方词书管理器
 * @param parent 父对象
 */
BookMgr::BookMgr(QObject *parent)
    : QObject(parent)
{
    // 注册网络请求回包逻辑函数
    initBookMgrHandler();
    // 网络请求结束信号，接下根据请求id调用相应的回调函数
    connect(HttpMgr::GetInstance().get(), &HttpMgr::sig_book_mod_finish, this, &BookMgr::slot_book_mod_finish);
    // 接收到http错误信号，清空一些状态缓存
    connect(HttpMgr::GetInstance().get(), &HttpMgr::sig_http_failed, this, &BookMgr::slot_http_failed);
}

/*
 * RequestOfficialBooks请求官方词书列表
 */
void BookMgr::RequestOfficialBooks()
{
    if (UserMgr::GetInstance()->GetUserToken().isEmpty()) {
        emit sig_bookmgr_error(kLoginRequiredError);
        return;
    }

    QJsonObject data;
    data["limit"] = kBookListLimit;
    data["offset"] = 0;

    HttpMgr::GetInstance()->PostHttpJson(BOOK_MGR, ID_BOOK_LIST_RSP, kBook_List, data);
}

/*
 * SyncOfficialBook同步官方词书
 * @param serverBookId 服务端词书ID
 */
void BookMgr::SyncOfficialBook(int serverBookId)
{
    if (UserMgr::GetInstance()->GetUserToken().isEmpty()) {
        emit sig_bookmgr_error(kLoginRequiredError);
        return;
    }

    if (_sync.active || _userBookSyncRunning) {
        emit sig_bookmgr_error(QStringLiteral("正在同步词书，请稍后再试"));
        return;
    }

    if (serverBookId <= 0) {
        emit sig_bookmgr_error(QStringLiteral("同步的词书ID错误"));
        return;
    }

    requestBookInfo(serverBookId, true, false);
}

/*
 * SyncCurrentUserBooks同步当前用户已经绑定的服务端词书
 */
void BookMgr::SyncCurrentUserBooks()
{
    if (UserMgr::GetInstance()->GetUserToken().isEmpty()) {
        return;
    }

    if (_sync.active || _userBookSyncRunning) {
        return;
    }

    _pendingUserBookIds.clear();
    _userBookSyncRunning = true;
    // 登录成功后先通知界面按当前用户读取本地缓存，再开始后台刷新服务端数据
    const bool hasLocalBooks = hasCurrentUserLocalBooks();
    emit sig_local_books_changed();
    if (!hasLocalBooks) {
        qInfo() << "当前用户没有本地词书缓存，准备从服务端拉取已绑定词书";
    }

    _requestUserBooksAfterUpload = startUploadLocalChanges();
    if (!_requestUserBooksAfterUpload) {
        requestUserBooks(0);
    }
}

/*
 * UnbindOfficialBook解绑当前用户官方词书
 * @param serverBookId 服务端词书ID
 */
void BookMgr::UnbindOfficialBook(int serverBookId)
{
    if (serverBookId <= 0 || UserMgr::GetInstance()->GetUserToken().isEmpty()) {
        return;
    }

    QJsonObject data;
    data["bookId"] = serverBookId;

    HttpMgr::GetInstance()->PostHttpJson(BOOK_MGR, ID_BOOK_UNBIND_RSP, kBook_Unbind, data);
}

/*
 * UploadLocalChanges上传当前用户本地待同步变更
 */
void BookMgr::UploadLocalChanges()
{
    // 用户单词级变更暂时不启用，后续恢复用户自定义翻译或删除单词时再开启
    return;
}

/*
 * startUploadLocalChanges启动当前用户本地待同步变更上传
 */
bool BookMgr::startUploadLocalChanges()
{
    // 用户单词级变更暂时不启用，登录后的词书同步直接进入服务端词书拉取
    return false;
}

/*
 * slot_book_mod_finish处理词书模块HTTP回包
 * @param reqId 请求ID
 * @param data 响应数据
 */
void BookMgr::slot_book_mod_finish(int reqId, QJsonObject data)
{
    auto iterFind = _handlers.find(reqId);
    if (iterFind == _handlers.end()) {
        emit sig_bookmgr_error("出现错误，reqId：" + QString::number(reqId) + "的回包逻辑未注册");
        return;
    }

    iterFind.value()(data);
}

/*
 * slot_http_failed处理词书模块HTTP失败请求
 * @param modId 请求所属模块ID
 * @param reqId 请求ID
 * @param message 错误提示
 */
void BookMgr::slot_http_failed(int modId, int reqId, QString message)
{
    Q_UNUSED(reqId)
    Q_UNUSED(message)
    if (modId != BOOK_MGR) {
        return;
    }

    if (reqId == ID_BOOK_UPLOAD_CHANGES_RSP) {
        _pendingUploadChangeIds.clear();
        _uploadChangesRunning = false;
        if (_requestUserBooksAfterUpload) {
            _requestUserBooksAfterUpload = false;
            requestUserBooks(0);
        }
        return;
    }

    _nextAutoSync = false;
    _nextBindAfterFinish = false;
    if (_sync.active || _userBookSyncRunning) {
        _sync = SyncContext{};
        _pendingUserBookIds.clear();
        _userBookSyncRunning = false;
        emit sig_user_books_sync_finished();
    }
}

/*
 * initBookMgrHandler注册词书模块回包处理函数
 */
void BookMgr::initBookMgrHandler()
{
    // 获取词书列表回包
    _handlers.insert(ID_BOOK_LIST_RSP, [this](const QJsonObject &data) {
        const QJsonValue booksValue = data.value("books");
        if (!booksValue.isArray()) {
            emit sig_bookmgr_error(kInvalidBookListResponseError);
            return;
        }

        QVariantList list;
        const QJsonArray books = booksValue.toArray();
        for (const QJsonValue &bookValue : books) {
            if (!bookValue.isObject()) {
                emit sig_bookmgr_error(kInvalidBookListResponseError);
                return;
            }

            list.append(buildOfficialBookItem(bookValue.toObject()));
        }

        emit sig_official_books_loaded(list);
    });

    _handlers.insert(ID_BOOK_INFO_RSP, [this](const QJsonObject &data) {
        const int serverBookId = data.value("id").toInt();
        const int version = data.value("version").toInt();
        const int wordCount = data.value("wordCount").toInt();
        const QString title = data.value("title").toString();
        if (serverBookId <= 0 || version <= 0 || wordCount < 0 || title.isEmpty()) {
            emit sig_bookmgr_error(kInvalidBookInfoResponseError);
            return;
        }

        const int localBookId = upsertBookShell(data);
        if (localBookId <= 0) {
            failSync(kDatabaseError);
            return;
        }

        _sync = SyncContext{};
        _sync.active = true;
        _sync.serverBookId = serverBookId;
        _sync.localBookId = localBookId;
        _sync.version = version;
        _sync.total = wordCount;
        _sync.loaded = 0;
        _sync.title = title;
        _sync.description = data.value("description").toString();
        _sync.language = data.value("language").toString();
        _sync.category = data.value("category").toInt();
        _sync.autoSync = _nextAutoSync;
        _sync.bindAfterFinish = _nextBindAfterFinish;
        _nextAutoSync = false;
        _nextBindAfterFinish = false;

        emit sig_book_sync_progress(0, wordCount);
        requestBookWords(0);
    });

    _handlers.insert(ID_BOOK_ALL_WORDS_RSP, [this](const QJsonObject &data) {
        if (!_sync.active) {
            return;
        }

        const int serverBookId = data.value("bookId").toInt();
        const int total = data.value("total").toInt();
        const int offset = data.value("offset").toInt();
        const QJsonValue wordsValue = data.value("words");
        if (serverBookId != _sync.serverBookId || total < 0 || offset < 0 || !wordsValue.isArray()) {
            failSync(QStringLiteral("官方词书单词回包格式错误"));
            return;
        }

        const QJsonArray words = wordsValue.toArray();
        if (!saveWordsPage(words, offset)) {
            failSync(kDatabaseError);
            return;
        }

        _sync.loaded = offset + words.size();
        _sync.total = total;
        emit sig_book_sync_progress(_sync.loaded, _sync.total);

        if (_sync.loaded < _sync.total && !words.isEmpty()) {
            requestBookWords(_sync.loaded);
            return;
        }

        if (!finishSyncBook()) {
            failSync(kDatabaseError);
            return;
        }

        const bool autoSync = _sync.autoSync;
        const bool bindAfterFinish = _sync.bindAfterFinish;
        const int finishedServerBookId = _sync.serverBookId;
        const int finishedVersion = _sync.version;
        _sync = SyncContext{};
        if (!autoSync) {
            emit sig_book_sync_success();
        }
        emit sig_local_books_changed();

        if (bindAfterFinish) {
            requestBindUserBook(finishedServerBookId, finishedVersion);
        }

        if (autoSync) {
            syncNextUserBook();
            return;
        }

        RequestOfficialBooks();
    });

    _handlers.insert(ID_BOOK_USER_BOOKS_RSP, [this](const QJsonObject &data) {
        const QJsonValue booksValue = data.value("books");
        const int limit = data.value("limit").toInt(kBookListLimit);
        const int offset = data.value("offset").toInt(0);
        if (!booksValue.isArray()) {
            _userBookSyncRunning = false;
            emit sig_bookmgr_error(kInvalidUserBooksResponseError);
            return;
        }

        const QJsonArray books = booksValue.toArray();
        for (const QJsonValue &bookValue : books) {
            if (!bookValue.isObject()) {
                _userBookSyncRunning = false;
                emit sig_bookmgr_error(kInvalidUserBooksResponseError);
                return;
            }

            const QJsonObject book = bookValue.toObject();
            const int serverBookId = book.value("id").toInt();
            const int serverVersion = book.value("version").toInt();
            if (serverBookId <= 0 || serverVersion <= 0) {
                _userBookSyncRunning = false;
                emit sig_bookmgr_error(kInvalidUserBooksResponseError);
                return;
            }

            const QVariantMap localBook = queryLocalOfficialBook(serverBookId);
            const bool exists = localBook.value("exists").toBool();
            const int localVersion = localBook.value("version").toInt();
            const bool allowUpdate = localBook.value("allowUpdate", true).toBool();
            const bool isSystem = localBook.value("isSystem").toBool();

            // 系统内置词书不走用户后台更新，普通词书缺失或版本落后时加入同步队列
            if (!isSystem && (!exists || (allowUpdate && localVersion < serverVersion))) {
                _pendingUserBookIds.enqueue(serverBookId);
            }
        }

        if (books.size() >= limit && limit > 0) {
            requestUserBooks(offset + books.size());
            return;
        }

        syncNextUserBook();
    });

    _handlers.insert(ID_BOOK_BIND_RSP, [this](const QJsonObject &data) {
        Q_UNUSED(data)
        updateLocalBookSyncState();
    });

    _handlers.insert(ID_BOOK_UNBIND_RSP, [this](const QJsonObject &data) {
        Q_UNUSED(data)
        updateLocalBookSyncState();
    });

    _handlers.insert(ID_BOOK_UPLOAD_CHANGES_RSP, [this](const QJsonObject &data) {
        Q_UNUSED(data)
        if (!markPendingUploadChangesUploaded()) {
            qWarning() << "标记本地变更上传完成失败";
        }

        _pendingUploadChangeIds.clear();
        _uploadChangesRunning = false;
        updateLocalBookSyncState();
        if (_requestUserBooksAfterUpload) {
            _requestUserBooksAfterUpload = false;
            requestUserBooks(0);
        }
    });
}

/*
 * requestBookInfo请求官方词书信息
 * @param serverBookId 服务端词书ID
 * @param bindAfterFinish 同步完成后是否绑定服务端用户词书
 * @param autoSync 是否为后台同步
 */
void BookMgr::requestBookInfo(int serverBookId, bool bindAfterFinish, bool autoSync)
{
    _nextBindAfterFinish = bindAfterFinish;
    _nextAutoSync = autoSync;

    QJsonObject data;
    data["bookId"] = serverBookId;

    HttpMgr::GetInstance()->PostHttpJson(BOOK_MGR, ID_BOOK_INFO_RSP, kBook_Info, data);
}

/*
 * requestUserBooks请求当前用户已经绑定的服务端词书
 * @param offset 分页偏移量
 */
void BookMgr::requestUserBooks(int offset)
{
    QJsonObject data;
    data["limit"] = kBookListLimit;
    data["offset"] = offset;

    HttpMgr::GetInstance()->PostHttpJson(BOOK_MGR, ID_BOOK_USER_BOOKS_RSP, kBook_UserBooks, data);
}

/*
 * requestBookWords请求官方词书分页单词
 * @param offset 分页偏移量
 */
void BookMgr::requestBookWords(int offset)
{
    QJsonObject data;
    data["bookId"] = _sync.serverBookId;
    data["limit"] = kWordSyncLimit;
    data["offset"] = offset;

    HttpMgr::GetInstance()->PostHttpJson(BOOK_MGR, ID_BOOK_ALL_WORDS_RSP, kBook_AllWords, data);
}

/*
 * requestBindUserBook请求绑定当前用户和官方词书
 * @param serverBookId 服务端词书ID
 * @param version 本地已经同步的词书版本
 */
void BookMgr::requestBindUserBook(int serverBookId, int version)
{
    QJsonObject data;
    data["bookId"] = serverBookId;
    data["version"] = version;

    HttpMgr::GetInstance()->PostHttpJson(BOOK_MGR, ID_BOOK_BIND_RSP, kBook_Bind, data);
}

/*
 * syncNextUserBook同步队列中的下一本用户词书
 */
void BookMgr::syncNextUserBook()
{
    if (!_pendingUserBookIds.isEmpty()) {
        const int serverBookId = _pendingUserBookIds.dequeue();
        requestBookInfo(serverBookId, false, true);
        return;
    }

    _userBookSyncRunning = false;
    updateLocalBookSyncState();
    emit sig_user_books_sync_finished();
}

/*
 * buildOfficialBookItem构造QML展示的官方词书数据
 * @param book 官方词书JSON数据
 */
QVariantMap BookMgr::buildOfficialBookItem(const QJsonObject &book) const
{
    const int serverBookId = book.value("id").toInt();
    const int serverVersion = book.value("version").toInt();
    const QVariantMap localBook = queryLocalOfficialBook(serverBookId);
    const bool exists = localBook.value("exists").toBool();
    const int localVersion = localBook.value("version").toInt();
    const bool allowUpdate = localBook.value("allowUpdate", true).toBool();
    const bool isSystem = localBook.value("isSystem").toBool();

    QString actionText = QStringLiteral("导入");
    bool canSync = true;
    if (exists && isSystem) {
        actionText = QStringLiteral("系统内置");
        canSync = false;
    } else if (exists && !allowUpdate) {
        actionText = QStringLiteral("不可更新");
        canSync = false;
    } else if (exists && localVersion < serverVersion) {
        actionText = QStringLiteral("更新");
    } else if (exists) {
        actionText = QStringLiteral("已是最新");
        canSync = false;
    }

    QVariantMap item;
    item.insert("serverBookId", serverBookId);
    item.insert("title", book.value("title").toString());
    item.insert("description", book.value("description").toString());
    item.insert("category", book.value("category").toInt());
    item.insert("language", book.value("language").toString());
    item.insert("version", serverVersion);
    item.insert("wordCount", book.value("wordCount").toInt());
    item.insert("localVersion", localVersion);
    item.insert("actionText", actionText);
    item.insert("canSync", canSync);
    return item;
}

/*
 * queryLocalOfficialBook查询本地官方词书状态
 * @param serverBookId 服务端词书ID
 */
QVariantMap BookMgr::queryLocalOfficialBook(int serverBookId) const
{
    QVariantMap result;
    result.insert("exists", false);
    result.insert("version", 0);
    result.insert("isSystem", false);
    result.insert("allowUpdate", true);
    result.insert("allowDelete", true);

    QSqlQuery query(QSqlDatabase::database());
    query.prepare(R"SQL(
        select id, version, is_system, allow_update, allow_delete
        from books
        where server_book_id = :server_book_id
          and status = 1
          and (is_system = 1 or owner_user_id = :owner_user_id)
        order by is_system desc, id
        limit 1
    )SQL");
    query.bindValue(":server_book_id", serverBookId);
    query.bindValue(":owner_user_id", UserMgr::GetInstance()->GetUserId());
    if (!query.exec()) {
        qWarning() << "查询本地官方词书失败:" << query.lastError();
        return result;
    }

    if (query.next()) {
        result.insert("exists", true);
        result.insert("id", query.value("id").toInt());
        result.insert("version", query.value("version").toInt());
        result.insert("isSystem", query.value("is_system").toInt() == 1);
        result.insert("allowUpdate", query.value("allow_update").toInt() == 1);
        result.insert("allowDelete", query.value("allow_delete").toInt() == 1);
    }

    return result;
}

/*
 * upsertBookShell写入或更新官方词书基础信息
 * @param book 官方词书JSON数据
 */
int BookMgr::upsertBookShell(const QJsonObject &book)
{
    const int serverBookId = book.value("id").toInt();
    const int ownerUserId = UserMgr::GetInstance()->GetUserId();
    if (ownerUserId <= 0) {
        return 0;
    }

    QSqlDatabase db = QSqlDatabase::database();
    QSqlQuery query(db);

    query.prepare("select id from books where owner_user_id = :owner_user_id and server_book_id = :server_book_id");
    query.bindValue(":owner_user_id", ownerUserId);
    query.bindValue(":server_book_id", serverBookId);
    if (!query.exec()) {
        qWarning() << "查询本地词书失败:" << query.lastError();
        return 0;
    }

    if (query.next()) {
        const int localBookId = query.value("id").toInt();
        QSqlQuery updateQuery(db);
        updateQuery.prepare(R"SQL(
            update books
            set title = :title,
                description = :description,
                category = :category,
                language = :language,
                word_count = :word_count,
                source_type = 2,
                is_system = 0,
                allow_update = 1,
                allow_delete = 1,
                status = 1,
                updated_at = CURRENT_TIMESTAMP
            where id = :id
              and owner_user_id = :owner_user_id
        )SQL");
        updateQuery.bindValue(":title", book.value("title").toString());
        updateQuery.bindValue(":description", book.value("description").toString());
        updateQuery.bindValue(":category", book.value("category").toInt());
        updateQuery.bindValue(":language", book.value("language").toString());
        updateQuery.bindValue(":word_count", book.value("wordCount").toInt());
        updateQuery.bindValue(":id", localBookId);
        updateQuery.bindValue(":owner_user_id", ownerUserId);
        if (!updateQuery.exec()) {
            qWarning() << "更新本地词书失败:" << updateQuery.lastError();
            return 0;
        }

        return localBookId;
    }

    QSqlQuery insertQuery(db);
    insertQuery.prepare(R"SQL(
        insert into books (server_book_id, owner_user_id, source_type, title, description, category, language, version, word_count, status, is_system, allow_update, allow_delete, created_at, updated_at)
        values (:server_book_id, :owner_user_id, 2, :title, :description, :category, :language, 0, :word_count, 1, 0, 1, 1, CURRENT_TIMESTAMP, CURRENT_TIMESTAMP)
    )SQL");
    insertQuery.bindValue(":server_book_id", serverBookId);
    insertQuery.bindValue(":owner_user_id", ownerUserId);
    insertQuery.bindValue(":title", book.value("title").toString());
    insertQuery.bindValue(":description", book.value("description").toString());
    insertQuery.bindValue(":category", book.value("category").toInt());
    insertQuery.bindValue(":language", book.value("language").toString());
    insertQuery.bindValue(":word_count", book.value("wordCount").toInt());
    if (!insertQuery.exec()) {
        qWarning() << "插入本地词书失败:" << insertQuery.lastError();
        return 0;
    }

    return insertQuery.lastInsertId().toInt();
}

/*
 * saveWordsPage保存官方词书分页单词
 * @param words 单词数组
 * @param offset 分页偏移量
 */
bool BookMgr::saveWordsPage(const QJsonArray &words, int offset)
{
    QSqlDatabase db = QSqlDatabase::database();
    if (!db.transaction()) {
        qWarning() << "开启词书同步事务失败:" << db.lastError();
        return false;
    }

    for (int index = 0; index < words.size(); ++index) {
        if (!words.at(index).isObject()) {
            db.rollback();
            return false;
        }

        const QJsonObject word = words.at(index).toObject();
        const int localWordId = ensureLocalWord(word);
        if (localWordId <= 0 || !upsertBookWord(localWordId, word, offset + index)) {
            db.rollback();
            return false;
        }
    }

    if (!db.commit()) {
        qWarning() << "提交词书同步事务失败:" << db.lastError();
        return false;
    }

    return true;
}

/*
 * ensureLocalWord确保单词基础信息存在
 * @param word 单词JSON数据
 */
int BookMgr::ensureLocalWord(const QJsonObject &word)
{
    const int serverWordId = word.value("wordId").toInt();
    const QString wordText = word.value("word").toString();
    const QString phonetic = word.value("phonetic").toString();
    if (serverWordId <= 0 || wordText.isEmpty()) {
        return 0;
    }

    QSqlDatabase db = QSqlDatabase::database();
    QSqlQuery query(db);
    query.prepare("select id from words where server_word_id = :server_word_id or word = :word order by server_word_id is null");
    query.bindValue(":server_word_id", serverWordId);
    query.bindValue(":word", wordText);
    if (!query.exec()) {
        qWarning() << "查询本地单词失败:" << query.lastError();
        return 0;
    }

    if (query.next()) {
        const int localWordId = query.value("id").toInt();
        QSqlQuery updateQuery(db);
        updateQuery.prepare(R"SQL(
            update words
            set server_word_id = :server_word_id,
                word = :word,
                phonetic = :phonetic,
                updated_at = CURRENT_TIMESTAMP
            where id = :id
        )SQL");
        updateQuery.bindValue(":server_word_id", serverWordId);
        updateQuery.bindValue(":word", wordText);
        updateQuery.bindValue(":phonetic", phonetic);
        updateQuery.bindValue(":id", localWordId);
        if (!updateQuery.exec()) {
            qWarning() << "更新本地单词失败:" << updateQuery.lastError();
            return 0;
        }

        return localWordId;
    }

    QSqlQuery insertQuery(db);
    insertQuery.prepare(R"SQL(
        insert into words (server_word_id, word, phonetic, created_at, updated_at)
        values (:server_word_id, :word, :phonetic, CURRENT_TIMESTAMP, CURRENT_TIMESTAMP)
    )SQL");
    insertQuery.bindValue(":server_word_id", serverWordId);
    insertQuery.bindValue(":word", wordText);
    insertQuery.bindValue(":phonetic", phonetic);
    if (!insertQuery.exec()) {
        qWarning() << "插入本地单词失败:" << insertQuery.lastError();
        return 0;
    }

    return insertQuery.lastInsertId().toInt();
}

/*
 * upsertBookWord写入或更新词书单词关系
 * @param localWordId 本地单词ID
 * @param word 单词JSON数据
 * @param sortOrder 单词排序
 */
bool BookMgr::upsertBookWord(int localWordId, const QJsonObject &word, int sortOrder)
{
    QSqlDatabase db = QSqlDatabase::database();
    QSqlQuery query(db);
    query.prepare("select id from book_words where book_id = :book_id and word_id = :word_id");
    query.bindValue(":book_id", _sync.localBookId);
    query.bindValue(":word_id", localWordId);
    if (!query.exec()) {
        qWarning() << "查询本地词书单词关系失败:" << query.lastError();
        return false;
    }

    if (query.next()) {
        QSqlQuery updateQuery(db);
        updateQuery.prepare(R"SQL(
            update book_words
            set translate = :translate,
                sort_order = :sort_order,
                status = 1,
                updated_at = CURRENT_TIMESTAMP
            where id = :id
        )SQL");
        updateQuery.bindValue(":translate", word.value("translate").toString());
        updateQuery.bindValue(":sort_order", sortOrder);
        updateQuery.bindValue(":id", query.value("id").toInt());
        if (!updateQuery.exec()) {
            qWarning() << "更新本地词书单词关系失败:" << updateQuery.lastError();
            return false;
        }

        return true;
    }

    QSqlQuery insertQuery(db);
    insertQuery.prepare(R"SQL(
        insert into book_words (book_id, word_id, translate, sort_order, status, created_at, updated_at)
        values (:book_id, :word_id, :translate, :sort_order, 1, CURRENT_TIMESTAMP, CURRENT_TIMESTAMP)
    )SQL");
    insertQuery.bindValue(":book_id", _sync.localBookId);
    insertQuery.bindValue(":word_id", localWordId);
    insertQuery.bindValue(":translate", word.value("translate").toString());
    insertQuery.bindValue(":sort_order", sortOrder);
    if (!insertQuery.exec()) {
        qWarning() << "插入本地词书单词关系失败:" << insertQuery.lastError();
        return false;
    }

    return true;
}

/*
 * finishSyncBook完成官方词书同步
 */
bool BookMgr::finishSyncBook()
{
    QSqlQuery query(QSqlDatabase::database());
    query.prepare(R"SQL(
        update books
        set version = :version,
            word_count = :word_count,
            status = 1,
            synced_at = CURRENT_TIMESTAMP,
            updated_at = CURRENT_TIMESTAMP
        where id = :id
    )SQL");
    query.bindValue(":version", _sync.version);
    query.bindValue(":word_count", _sync.total);
    query.bindValue(":id", _sync.localBookId);
    if (!query.exec()) {
        qWarning() << "完成词书同步失败:" << query.lastError();
        return false;
    }

    return query.numRowsAffected() > 0;
}

/*
 * updateLocalBookSyncState更新当前用户本地词书同步时间
 */
bool BookMgr::updateLocalBookSyncState()
{
    const int userId = UserMgr::GetInstance()->GetUserId();
    if (userId <= 0) {
        return false;
    }

    QSqlQuery query(QSqlDatabase::database());
    query.prepare(R"SQL(
        insert into local_user_sync_state (user_id, last_book_sync_at, last_upload_sync_at, created_at, updated_at)
        values (:user_id, CURRENT_TIMESTAMP, CURRENT_TIMESTAMP, CURRENT_TIMESTAMP, CURRENT_TIMESTAMP)
        on conflict(user_id)
        do update set
            last_book_sync_at = CURRENT_TIMESTAMP,
            last_upload_sync_at = CURRENT_TIMESTAMP,
            updated_at = CURRENT_TIMESTAMP
    )SQL");
    query.bindValue(":user_id", userId);
    if (!query.exec()) {
        qWarning() << "更新本地用户词书同步状态失败:" << query.lastError();
        return false;
    }

    return true;
}

/*
 * hasCurrentUserLocalBooks判断当前用户是否已有本地词书缓存
 */
bool BookMgr::hasCurrentUserLocalBooks() const
{
    const int userId = UserMgr::GetInstance()->GetUserId();
    if (userId <= 0) {
        return false;
    }

    QSqlQuery query(QSqlDatabase::database());
    query.prepare("select 1 from books where owner_user_id = :owner_user_id and status = 1 limit 1");
    query.bindValue(":owner_user_id", userId);
    if (!query.exec()) {
        qWarning() << "检查当前用户本地词书缓存失败:" << query.lastError();
        return false;
    }

    return query.next();
}

/*
 * markPendingUploadChangesUploaded标记当前批次本地变更已上传
 */
bool BookMgr::markPendingUploadChangesUploaded()
{
    if (_pendingUploadChangeIds.isEmpty()) {
        return true;
    }

    QSqlDatabase db = QSqlDatabase::database();
    if (!db.transaction()) {
        qWarning() << "标记本地变更上传事务开启失败:" << db.lastError();
        return false;
    }

    QSqlQuery query(db);
    query.prepare(R"SQL(
        update local_sync_changes
        set status = 1,
            uploaded_at = CURRENT_TIMESTAMP,
            updated_at = CURRENT_TIMESTAMP
        where id = :id
    )SQL");

    for (int changeId : _pendingUploadChangeIds) {
        query.bindValue(":id", changeId);
        if (!query.exec()) {
            qWarning() << "标记本地变更上传完成失败:" << query.lastError();
            db.rollback();
            return false;
        }
    }

    if (!db.commit()) {
        qWarning() << "标记本地变更上传事务提交失败:" << db.lastError();
        return false;
    }

    return true;
}

/*
 * failSync终止当前同步并提示错误
 * @param message 错误提示
 */
void BookMgr::failSync(const QString &message)
{
    const bool autoSync = _sync.autoSync;
    _sync = SyncContext{};
    if (autoSync) {
        _pendingUserBookIds.clear();
        _userBookSyncRunning = false;
        emit sig_user_books_sync_finished();
    }

    emit sig_bookmgr_error(message);
}
