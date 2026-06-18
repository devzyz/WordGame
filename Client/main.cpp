#include <QCoreApplication>
#include <QDebug>
#include <QGuiApplication>
#include <QJsonObject>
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

    QObject::connect(&authManager, &AuthMgr::sig_login_success, &resourceManager, [&resourceManager](const QString &username, const QJsonObject &icon) {
        Q_UNUSED(username)
        resourceManager.SyncCurrentUserIcon(icon);
    });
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
