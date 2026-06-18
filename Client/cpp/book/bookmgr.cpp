#include "bookmgr.h"

#include "../database/BooksDao.h"
#include "../network/httpmgr.h"
#include "../user/usermgr.h"
#include "../utils/const.h"

#include <QDebug>
#include <QJsonArray>
#include <QJsonValue>
#include <QVariantMap>

namespace {
const char *kBookList = "/api/v1/book/list";
const char *kBookUserBooks = "/api/v1/book/user_books";
const char *kBookBind = "/api/v1/book/bind";
const char *kBookUnbind = "/api/v1/book/unbind";
const char *kBookInfo = "/api/v1/book/info";
const char *kBookAllWords = "/api/v1/book/all_words";
constexpr int kBookListLimit = 100;
constexpr int kWordSyncLimit = 1000;

const QString kInvalidBookListResponseError = QStringLiteral("官方词书列表回包格式错误");
const QString kInvalidBookInfoResponseError = QStringLiteral("官方词书信息回包格式错误");
const QString kInvalidBookWordsResponseError = QStringLiteral("官方词书单词回包格式错误");
const QString kInvalidUserBooksResponseError = QStringLiteral("用户词书同步列表回包格式错误");
const QString kLoginRequiredError = QStringLiteral("请先登录");
const QString kDatabaseError = QStringLiteral("本地数据库写入失败");
}

BookMgr::BookMgr(QObject *parent)
    : QObject(parent)
{
    initBookMgrHandler();
    connect(HttpMgr::GetInstance().get(), &HttpMgr::sig_book_mod_finish, this, &BookMgr::slot_book_mod_finish);
    connect(HttpMgr::GetInstance().get(), &HttpMgr::sig_http_failed, this, &BookMgr::slot_http_failed);
}

void BookMgr::RequestOfficialBooks()
{
    if (UserMgr::GetInstance()->GetUserToken().isEmpty()) {
        emit sig_bookmgr_error(kLoginRequiredError);
        return;
    }

    QJsonObject data;
    data["limit"] = kBookListLimit;
    data["offset"] = 0;

    HttpMgr::GetInstance()->PostHttpJson(BOOK_MGR, ID_BOOK_LIST_RSP, kBookList, data);
}

bool BookMgr::HasLogin() const
{
    return !UserMgr::GetInstance()->GetUserToken().isEmpty();
}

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

    const bool hasLocalBooks = hasCurrentUserLocalBooks();
    emit sig_local_books_changed();
    if (!hasLocalBooks) {
        qInfo() << "当前用户没有本地词书缓存，准备从服务端拉取已绑定词书";
    }

    requestUserBooks(0);
}

void BookMgr::UnbindOfficialBook(int serverBookId)
{
    if (serverBookId <= 0 || UserMgr::GetInstance()->GetUserToken().isEmpty()) {
        return;
    }

    QJsonObject data;
    data["bookId"] = serverBookId;

    HttpMgr::GetInstance()->PostHttpJson(BOOK_MGR, ID_BOOK_UNBIND_RSP, kBookUnbind, data);
}

void BookMgr::slot_book_mod_finish(int reqId, QJsonObject data)
{
    auto iterFind = _handlers.find(reqId);
    if (iterFind == _handlers.end()) {
        emit sig_bookmgr_error(QStringLiteral("出现错误，reqId=%1 的回包逻辑未注册").arg(reqId));
        return;
    }

    iterFind.value()(data);
}

void BookMgr::slot_http_failed(int modId, int reqId, QString message)
{
    Q_UNUSED(reqId)
    Q_UNUSED(message)
    if (modId != BOOK_MGR) {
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

void BookMgr::initBookMgrHandler()
{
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

            const QVariantMap item = buildOfficialBookItem(bookValue.toObject());
            if (item.value("isSystem").toBool()) {
                continue;
            }

            list.append(item);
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
            failSync(kInvalidBookWordsResponseError);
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
}

void BookMgr::requestBookInfo(int serverBookId, bool bindAfterFinish, bool autoSync)
{
    _nextBindAfterFinish = bindAfterFinish;
    _nextAutoSync = autoSync;

    QJsonObject data;
    data["bookId"] = serverBookId;

    HttpMgr::GetInstance()->PostHttpJson(BOOK_MGR, ID_BOOK_INFO_RSP, kBookInfo, data);
}

void BookMgr::requestUserBooks(int offset)
{
    QJsonObject data;
    data["limit"] = kBookListLimit;
    data["offset"] = offset;

    HttpMgr::GetInstance()->PostHttpJson(BOOK_MGR, ID_BOOK_USER_BOOKS_RSP, kBookUserBooks, data);
}

void BookMgr::requestBookWords(int offset)
{
    QJsonObject data;
    data["bookId"] = _sync.serverBookId;
    data["limit"] = kWordSyncLimit;
    data["offset"] = offset;

    HttpMgr::GetInstance()->PostHttpJson(BOOK_MGR, ID_BOOK_ALL_WORDS_RSP, kBookAllWords, data);
}

void BookMgr::requestBindUserBook(int serverBookId, int version)
{
    QJsonObject data;
    data["bookId"] = serverBookId;
    data["version"] = version;

    HttpMgr::GetInstance()->PostHttpJson(BOOK_MGR, ID_BOOK_BIND_RSP, kBookBind, data);
}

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

QVariantMap BookMgr::buildOfficialBookItem(const QJsonObject &book) const
{
    const int serverBookId = book.value("id").toInt();
    const int serverVersion = book.value("version").toInt();
    const QVariantMap localBook = queryLocalOfficialBook(serverBookId);
    const bool exists = localBook.value("exists").toBool();
    const bool isSystem = localBook.value("isSystem").toBool();

    QString actionText = QStringLiteral("导入");
    bool canImport = true;
    if (exists) {
        actionText = QStringLiteral("已导入");
        canImport = false;
    }

    QVariantMap item;
    item.insert("serverBookId", serverBookId);
    item.insert("title", book.value("title").toString());
    item.insert("description", book.value("description").toString());
    item.insert("category", book.value("category").toInt());
    item.insert("language", book.value("language").toString());
    item.insert("version", serverVersion);
    item.insert("wordCount", book.value("wordCount").toInt());
    item.insert("localVersion", localBook.value("version").toInt());
    item.insert("isSystem", isSystem);
    item.insert("actionText", actionText);
    item.insert("canImport", canImport);
    return item;
}

QVariantMap BookMgr::queryLocalOfficialBook(int serverBookId) const
{
    return BooksDao().queryLocalOfficialBook(serverBookId, UserMgr::GetInstance()->GetUserId());
}

int BookMgr::upsertBookShell(const QJsonObject &book)
{
    return BooksDao().upsertBookShell(book, UserMgr::GetInstance()->GetUserId());
}

bool BookMgr::saveWordsPage(const QJsonArray &words, int offset)
{
    return BooksDao().saveWordsPage(_sync.localBookId, words, offset);
}

bool BookMgr::finishSyncBook()
{
    return BooksDao().finishSyncBook(_sync.localBookId, _sync.version, _sync.total);
}

bool BookMgr::updateLocalBookSyncState()
{
    return BooksDao().updateLocalBookSyncState(UserMgr::GetInstance()->GetUserId());
}

bool BookMgr::hasCurrentUserLocalBooks() const
{
    return BooksDao().hasCurrentUserLocalBooks(UserMgr::GetInstance()->GetUserId());
}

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
