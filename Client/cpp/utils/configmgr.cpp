#include "configmgr.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QUrl>

ConfigMgr::ConfigMgr()
{
    LoadConfig();
}

// 获取到server的地址
QString ConfigMgr::GetServerPath() const
{
    return _server_path;
}

// 加载config.ini文件
void ConfigMgr::LoadConfig()
{
    const QString configPath = FindConfigPath();
    QSettings settings(configPath, QSettings::IniFormat);

    // 开发环境，默认值localhost:9060 todo...
    const QString host = settings.value("Server/Host", "localhost").toString().trimmed();
    const QString port = settings.value("Server/Port", "9060").toString().trimmed();

    _server_path = "http://" + host + ":" + port;
}

// 查找config.ini文件
QString ConfigMgr::FindConfigPath() const
{
    // 所有候选的位置
    const QStringList candidates = {
        QCoreApplication::applicationDirPath() + "/config.ini",
        QDir::currentPath() + "/config.ini",
        ":/WordGame/config.ini",
        ":/config.ini"
    };

    // 枚举每个位置，找到config.ini的存放位置
    for (const QString &path : candidates) {
        if (QFile::exists(path)) {
            return path;
        }
    }

    // 找不到则返回根目录中的config.ini文件
    return QDir::currentPath() + "/config.ini";
}
