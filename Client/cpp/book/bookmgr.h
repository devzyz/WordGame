#ifndef BOOKMGR_H
#define BOOKMGR_H

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QQueue>
#include <QVariantList>
#include <QVariantMap>
#include <functional>

class BookMgr : public QObject
{
    Q_OBJECT

public:
    explicit BookMgr(QObject *parent = nullptr);

    Q_INVOKABLE void RequestOfficialBooks();
    Q_INVOKABLE bool HasLogin() const;
    Q_INVOKABLE void SyncOfficialBook(int serverBookId);
    Q_INVOKABLE void SyncCurrentUserBooks();
    Q_INVOKABLE void UnbindOfficialBook(int serverBookId);

signals:
    void sig_official_books_loaded(QVariantList books);
    void sig_book_sync_progress(int loaded, int total);
    void sig_book_sync_success();
    void sig_local_books_changed();
    void sig_user_books_sync_finished();
    void sig_bookmgr_error(QString message);

private slots:
    void slot_book_mod_finish(int reqId, QJsonObject data);
    void slot_http_failed(int modId, int reqId, QString message);

private:
    struct SyncContext {
        bool active = false;
        int serverBookId = 0;
        int localBookId = 0;
        int version = 0;
        int total = 0;
        int loaded = 0;
        QString title;
        QString description;
        QString language;
        int category = 0;
        bool autoSync = false;
        bool bindAfterFinish = false;
    };

    using HttpHandler = std::function<void(const QJsonObject &data)>;

    void initBookMgrHandler();
    void requestBookInfo(int serverBookId, bool bindAfterFinish, bool autoSync);
    void requestUserBooks(int offset);
    void requestBookWords(int offset);
    void requestBindUserBook(int serverBookId, int version);
    void syncNextUserBook();
    QVariantMap buildOfficialBookItem(const QJsonObject &book) const;
    QVariantMap queryLocalOfficialBook(int serverBookId) const;
    int upsertBookShell(const QJsonObject &book);
    bool saveWordsPage(const QJsonArray &words, int offset);
    bool finishSyncBook();
    bool updateLocalBookSyncState();
    bool hasCurrentUserLocalBooks() const;
    void failSync(const QString &message);

    QHash<int, HttpHandler> _handlers;
    SyncContext _sync;
    QQueue<int> _pendingUserBookIds;
    bool _userBookSyncRunning = false;
    bool _nextBindAfterFinish = false;
    bool _nextAutoSync = false;
};

#endif // BOOKMGR_H
