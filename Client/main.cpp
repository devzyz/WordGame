// main.cpp负责初始化客户端程序，并注册数据库、网络、鉴权、词书、竞赛和资源管理模块
#include <QCoreApplication>
#include <QDebug>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <memory>

#include "cpp/auth/authmgr.h"
#include "cpp/book/bookmgr.h"
#include "cpp/competition/competitionmgr.h"
#include "cpp/database/BooksManager.h"
#include "cpp/database/DatabaseManager.h"
#include "cpp/database/WordsManager.h"
#include "cpp/network/httpmgr.h"
#include "cpp/resource/resourcemgr.h"

namespace {
constexpr bool kEnableLoginAutoBookSync = false; // 登录模块定稿前，暂时关闭登录后自动拉取词书
}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName("WordGame");
    QCoreApplication::setApplicationName("WordGame");

    QQmlApplicationEngine engine;
    std::unique_ptr<DatabaseManager> dbManager;
    try {
        dbManager = std::make_unique<DatabaseManager>();
    } catch (const std::exception &e) {
        qCritical() << "Fatal Error:" << e.what();
        return -1;
    }

    BooksManager dbBooksManager;
    WordsManager dbWordsManager;
    auto httpMgr = HttpMgr::GetInstance();
    AuthMgr authManager;
    BookMgr bookManager;
    CompetitionMgr competitionManager;
    ResourceMgr resourceManager;

    engine.rootContext()->setContextProperty("dbBooksLink", &dbBooksManager);
    engine.rootContext()->setContextProperty("dbWordsLink", &dbWordsManager);
    engine.rootContext()->setContextProperty("httpMgr", httpMgr.get());
    engine.rootContext()->setContextProperty("authMgr", &authManager);
    engine.rootContext()->setContextProperty("bookMgr", &bookManager);
    engine.rootContext()->setContextProperty("competitionMgr", &competitionManager);
    engine.rootContext()->setContextProperty("resourceMgr", &resourceManager);

    if (kEnableLoginAutoBookSync) {
        // 登录成功后同步当前用户词书，保持业务数据跟随登录用户切换
        QObject::connect(&authManager, &AuthMgr::sig_login_success, &bookManager, [&bookManager](const QString &username, const QJsonObject &icon) {
            Q_UNUSED(username)
            Q_UNUSED(icon)
            bookManager.SyncCurrentUserBooks();
        });
        // 自动登录成功后同样触发词书同步，避免启动后使用过期本地数据
        QObject::connect(&authManager, &AuthMgr::sig_auto_login_success, &bookManager, [&bookManager](const QString &username, const QJsonObject &icon) {
            Q_UNUSED(username)
            Q_UNUSED(icon)
            bookManager.SyncCurrentUserBooks();
        });
    }
    // 图标资源由ResourceMgr独立同步，避免AuthMgr混入文件缓存逻辑
    QObject::connect(&authManager, &AuthMgr::sig_login_success, &resourceManager, [&resourceManager](const QString &username, const QJsonObject &icon) {
        Q_UNUSED(username)
        resourceManager.SyncCurrentUserIcon(icon);
    });
    // 自动登录时也根据服务端图标元信息检查本地缓存
    QObject::connect(&authManager, &AuthMgr::sig_auto_login_success, &resourceManager, [&resourceManager](const QString &username, const QJsonObject &icon) {
        Q_UNUSED(username)
        resourceManager.SyncCurrentUserIcon(icon);
    });
    QObject::connect(&authManager, &AuthMgr::sig_logout_success, &bookManager, &BookMgr::sig_local_books_changed);

    const QUrl url(QStringLiteral("qrc:/WordGame/main.qml"));
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreated,
        &app,
        [url](QObject *obj, const QUrl &objUrl) {
            if (!obj && url == objUrl) {
                QCoreApplication::exit(-1);
            }
        },
        Qt::QueuedConnection);
    engine.load(url);

    return app.exec();
}
