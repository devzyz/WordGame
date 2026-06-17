// tokenstore.cpp实现客户端令牌存储封装，当前使用QSettings作为跨平台过渡方案
#include "tokenstore.h"

#include <QCoreApplication>
#include <QDir>
#include <QSettings>
#include <QStandardPaths>

namespace {

/*
 * authStatePath获取登录状态配置路径
 */
QString authStatePath()
{
    QString dirPath = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if (dirPath.isEmpty()) {
        dirPath = QCoreApplication::applicationDirPath();
    }

    QDir dir(dirPath);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    return dir.filePath("auth.ini");
}

}

/*
 * SaveSessionRefreshToken保存当前进程内刷新令牌
 * @param refreshToken 刷新令牌
 */
void TokenStore::SaveSessionRefreshToken(const QString &refreshToken)
{
    _sessionRefreshToken = refreshToken;
}

/*
 * LoadSessionRefreshToken读取当前进程内刷新令牌
 */
QString TokenStore::LoadSessionRefreshToken()
{
    return _sessionRefreshToken;
}

/*
 * SavePersistentRefreshToken保存本地持久化刷新令牌
 * @param refreshToken 刷新令牌
 */
void TokenStore::SavePersistentRefreshToken(const QString &refreshToken)
{
    QSettings settings(authStatePath(), QSettings::IniFormat);
    settings.beginGroup("Auth");
    settings.setValue("RefreshToken", refreshToken);
    settings.endGroup();
    settings.sync();
}

/*
 * LoadPersistentRefreshToken读取本地持久化刷新令牌
 */
QString TokenStore::LoadPersistentRefreshToken()
{
    QSettings settings(authStatePath(), QSettings::IniFormat);
    settings.beginGroup("Auth");
    const QString refreshToken = settings.value("RefreshToken").toString();
    settings.endGroup();
    return refreshToken;
}

/*
 * ClearPersistentRefreshToken清空本地持久化刷新令牌
 */
void TokenStore::ClearPersistentRefreshToken()
{
    QSettings settings(authStatePath(), QSettings::IniFormat);
    settings.beginGroup("Auth");
    settings.remove("");
    settings.endGroup();
    settings.sync();
}

/*
 * Clear清空所有刷新令牌
 */
void TokenStore::Clear()
{
    _sessionRefreshToken.clear();
    ClearPersistentRefreshToken();
}

QString TokenStore::_sessionRefreshToken;
