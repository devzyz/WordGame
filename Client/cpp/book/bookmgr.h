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

class BookMgr : public QObject {
    Q_OBJECT
public:
    explicit BookMgr(QObject *parent = nullptr);

    /*
     * RequestOfficialBooks请求官方词书列表
     */
    Q_INVOKABLE void RequestOfficialBooks();

    /*
     * SyncOfficialBook同步官方词书
     * @param serverBookId 服务端词书ID
     */
    Q_INVOKABLE void SyncOfficialBook(int serverBookId);

    /*
     * SyncCurrentUserBooks同步当前用户已经绑定的服务端词书
     */
    Q_INVOKABLE void SyncCurrentUserBooks();

    /*
     * UnbindOfficialBook解绑当前用户官方词书
     * @param serverBookId 服务端词书ID
     */
    Q_INVOKABLE void UnbindOfficialBook(int serverBookId);

    /*
     * UploadLocalChanges上传当前用户本地待同步变更
     */
    Q_INVOKABLE void UploadLocalChanges();

signals:
    // 官方词书列表加载完成
    void sig_official_books_loaded(QVariantList books);
    // 官方词书同步进度发生变化
    void sig_book_sync_progress(int loaded, int total);
    // 官方词书同步成功
    void sig_book_sync_success();
    // 本地词书数据发生变化
    void sig_local_books_changed();
    // 当前用户词书后台同步完成
    void sig_user_books_sync_finished();
    // 官方词书模块错误
    void sig_bookmgr_error(QString message);

private slots:
    /*
     * slot_book_mod_finish处理词书模块HTTP回包
     * @param reqId 请求ID
     * @param data 响应数据
     */
    void slot_book_mod_finish(int reqId, QJsonObject data);
    /*
     * slot_http_failed处理词书模块HTTP失败请求
     * @param modId 请求所属模块ID
     * @param reqId 请求ID
     * @param message 错误提示
     */
    void slot_http_failed(int modId, int reqId, QString message);

private:
    // 同步服务端词书的上下文
    struct SyncContext {
        bool active = false; // 是否正在同步
        int serverBookId = 0; // 服务端词书ID
        int localBookId = 0; // 本地词书ID
        int version = 0; // 服务端词书版本
        int total = 0; // 服务端单词总数
        int loaded = 0; // 已同步单词数量
        QString title; // 词书标题
        QString description; // 词书描述
        QString language; // 词书语言
        int category = 0; // 词书分类
        bool autoSync = false; // 是否为登录后的后台同步
        bool bindAfterFinish = false; // 同步完成后是否需要绑定服务端用户词书
    };

    using HttpHandler = std::function<void(const QJsonObject &data)>;

    /*
     * initBookMgrHandler注册词书模块回包处理函数
     */
    void initBookMgrHandler();

    /*
     * requestBookInfo请求官方词书信息
     * @param serverBookId 服务端词书ID
     */
    void requestBookInfo(int serverBookId, bool bindAfterFinish, bool autoSync);

    /*
     * requestUserBooks请求当前用户已经绑定的服务端词书
     * @param offset 分页偏移量
     */
    void requestUserBooks(int offset);

    /*
     * requestBookWords请求官方词书分页单词
     * @param offset 分页偏移量
     */
    void requestBookWords(int offset);

    /*
     * requestBindUserBook请求绑定当前用户和官方词书
     * @param serverBookId 服务端词书ID
     * @param version 本地已经同步的词书版本
     */
    void requestBindUserBook(int serverBookId, int version);

    /*
     * markPendingUploadChangesUploaded标记当前批次本地变更已上传
     */
    bool markPendingUploadChangesUploaded();

    /*
     * startUploadLocalChanges启动当前用户本地待同步变更上传
     */
    bool startUploadLocalChanges();

    /*
     * syncNextUserBook同步队列中的下一本用户词书
     */
    void syncNextUserBook();

    /*
     * buildOfficialBookItem构造QML展示的官方词书数据
     * @param book 官方词书JSON数据
     */
    QVariantMap buildOfficialBookItem(const QJsonObject &book) const;

    /*
     * queryLocalOfficialBook查询本地官方词书状态
     * @param serverBookId 服务端词书ID
     */
    QVariantMap queryLocalOfficialBook(int serverBookId) const;

    /*
     * upsertBookShell写入或更新官方词书基础信息
     * @param book 官方词书JSON数据
     */
    int upsertBookShell(const QJsonObject &book);

    /*
     * saveWordsPage保存官方词书分页单词
     * @param words 单词数组
     * @param offset 分页偏移量
     */
    bool saveWordsPage(const QJsonArray &words, int offset);

    /*
     * ensureLocalWord确保单词基础信息存在
     * @param word 单词JSON数据
     */
    int ensureLocalWord(const QJsonObject &word);

    /*
     * upsertBookWord写入或更新词书单词关系
     * @param localWordId 本地单词ID
     * @param word 单词JSON数据
     * @param sortOrder 单词排序
     */
    bool upsertBookWord(int localWordId, const QJsonObject &word, int sortOrder);

    /*
     * finishSyncBook完成官方词书同步
     */
    bool finishSyncBook();

    /*
     * updateLocalBookSyncState更新当前用户本地词书同步时间
     */
    bool updateLocalBookSyncState();

    /*
     * hasCurrentUserLocalBooks判断当前用户是否已有本地词书缓存
     */
    bool hasCurrentUserLocalBooks() const;

    /*
     * failSync终止当前同步并提示错误
     * @param message 错误提示
     */
    void failSync(const QString &message);

    QHash<int, HttpHandler> _handlers; // 网络请求的回包处理逻辑
    SyncContext _sync; // 当前同步上下文
    QQueue<int> _pendingUserBookIds; // 登录后等待后台同步的服务端词书ID队列
    QList<int> _pendingUploadChangeIds; // 当前正在上传的本地变更ID列表
    bool _userBookSyncRunning = false; // 当前用户词书后台同步是否正在运行
    bool _uploadChangesRunning = false; // 当前是否正在上传本地变更
    bool _requestUserBooksAfterUpload = false; // 本地变更上传完成后是否继续拉取用户词书
    bool _nextBindAfterFinish = false; // 下一次词书信息请求完成后是否需要绑定
    bool _nextAutoSync = false; // 下一次词书信息请求是否属于后台同步
};

#endif // BOOKMGR_H
