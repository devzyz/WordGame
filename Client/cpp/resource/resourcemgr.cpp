#include "resourcemgr.h"

#include "../auth/tokenrefresher.h"
#include "../database/ResourceDao.h"
#include "../user/usermgr.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHttpMultiPart>
#include <QHttpPart>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QNetworkRequest>
#include <QStandardPaths>
#include <QUrl>
#include <QVariant>

namespace {
constexpr int HttpSuccessStatusCode = 200;
constexpr int HttpUnauthorizedStatusCode = 401;
const char *kUser_IconDownload = "/api/v1/user/icon/download";
const char *kUser_IconUpload = "/api/v1/user/icon/upload";
const QString kIconType = QStringLiteral("icon");
const QString kDefaultError = QStringLiteral("图标资源同步失败");
const QString kLoginExpiredError = QStringLiteral("登录已过期，请重新登录");

QString cacheRootPath()
{
    QString dirPath = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    if (dirPath.isEmpty()) {
        dirPath = QCoreApplication::applicationDirPath() + "/Cache";
    }

    QDir dir(dirPath);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    return dir.filePath("resources");
}

QString extensionByContentType(const QString &contentType)
{
    if (contentType.contains("png", Qt::CaseInsensitive)) {
        return ".png";
    }
    if (contentType.contains("webp", Qt::CaseInsensitive)) {
        return ".webp";
    }
    if (contentType.contains("jpeg", Qt::CaseInsensitive) || contentType.contains("jpg", Qt::CaseInsensitive)) {
        return ".jpg";
    }

    return ".bin";
}

QString localFileUrl(const QString &localPath)
{
    return QUrl::fromLocalFile(localPath).toString();
}
}

ResourceMgr::ResourceMgr(QObject *parent)
    : QObject(parent)
{
}

void ResourceMgr::UploadCurrentUserIcon(const QString &filePath)
{
    if (UserMgr::GetInstance()->GetUserId() <= 0 || UserMgr::GetInstance()->GetUserToken().isEmpty()) {
        emit sig_resource_error(QStringLiteral("请先登录"));
        return;
    }

    QString localPath = filePath;
    const QUrl fileUrl(filePath);
    if (fileUrl.isLocalFile()) {
        localPath = fileUrl.toLocalFile();
    }

    QFileInfo fileInfo(localPath);
    if (!fileInfo.exists() || !fileInfo.isFile()) {
        emit sig_resource_error(QStringLiteral("图标文件不存在"));
        return;
    }

    SendIconUploadRequest(fileInfo.absoluteFilePath(), true);
}

void ResourceMgr::SendIconUploadRequest(const QString &localPath, bool enableTokenRefresh)
{
    const QString token = UserMgr::GetInstance()->GetUserToken();
    if (token.isEmpty()) {
        emit sig_resource_error(QStringLiteral("请先登录"));
        return;
    }

    QFileInfo fileInfo(localPath);
    if (!fileInfo.exists() || !fileInfo.isFile()) {
        emit sig_resource_error(QStringLiteral("图标文件不存在"));
        return;
    }

    QFile *file = new QFile(fileInfo.absoluteFilePath());
    if (!file->open(QIODevice::ReadOnly)) {
        delete file;
        emit sig_resource_error(QStringLiteral("图标文件打开失败"));
        return;
    }

    QHttpMultiPart *multiPart = new QHttpMultiPart(QHttpMultiPart::FormDataType);
    QHttpPart filePart;
    filePart.setHeader(QNetworkRequest::ContentDispositionHeader, QVariant(QString("form-data; name=\"file\"; filename=\"%1\"").arg(fileInfo.fileName())));
    filePart.setHeader(QNetworkRequest::ContentTypeHeader, QVariant("application/octet-stream"));
    filePart.setBodyDevice(file);
    file->setParent(multiPart);
    multiPart->append(filePart);

    _httpCore.PostMultipart(kUser_IconUpload, multiPart, HttpCore::BearerHeaders(token), [this, localPath, enableTokenRefresh](const HttpRawResult &result) {
        if (result.httpStatusCode == HttpUnauthorizedStatusCode && enableTokenRefresh) {
            TokenRefresher::GetInstance()->RefreshAccessToken([this, localPath](bool success, QJsonObject user) {
                Q_UNUSED(user)
                if (!success) {
                    emit sig_resource_error(kLoginExpiredError);
                    return;
                }

                SendIconUploadRequest(localPath, false);
            });
            return;
        }

        if (!result.networkOk || result.httpStatusCode != HttpSuccessStatusCode) {
            emit sig_resource_error(QStringLiteral("图标上传失败"));
            return;
        }

        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(result.body, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            emit sig_resource_error(QStringLiteral("图标上传回包格式错误"));
            return;
        }

        const QJsonObject response = document.object();
        if (response.value("code").toInt() != 0 || !response.value("data").isObject()) {
            emit sig_resource_error(response.value("message").toString(QStringLiteral("图标上传失败")));
            return;
        }

        const QJsonObject data = response.value("data").toObject();
        const QJsonObject icon = data.value("icon").isObject() ? data.value("icon").toObject() : QJsonObject();
        CacheUploadedIcon(icon, localPath);
        emit sig_icon_upload_success();
    });
}

void ResourceMgr::SyncCurrentUserIcon(const QJsonObject &icon)
{
    if (icon.isEmpty()) {
        emit sig_icon_cache_changed("");
        return;
    }

    const int resourceId = icon.value("resourceId").toInt();
    const QString sha256 = icon.value("sha256").toString();
    if (resourceId <= 0 || sha256.isEmpty()) {
        emit sig_icon_cache_changed("");
        return;
    }

    const QString localPath = FindLocalResourcePath(resourceId, sha256);
    if (!localPath.isEmpty() && QFileInfo::exists(localPath)) {
        emit sig_icon_cache_changed(localFileUrl(localPath));
        return;
    }

    DownloadCurrentUserIcon(icon);
}

QString ResourceMgr::FindLocalResourcePath(int resourceId, const QString &sha256) const
{
    return ResourceDao().findLocalResourcePath(resourceId, sha256);
}

void ResourceMgr::SaveLocalResource(int resourceId, int userId, const QString &sha256, int version, const QString &localPath, const QString &contentType, qint64 sizeBytes)
{
    ResourceDao().saveLocalResource(resourceId, userId, kIconType, sha256, version, localPath, contentType, sizeBytes);
}

QString ResourceMgr::BuildIconLocalPath(int userId, const QString &sha256, const QString &contentType) const
{
    QDir dir(cacheRootPath());
    const QString iconDir = QString("icon/%1").arg(userId);
    if (!dir.exists(iconDir)) {
        dir.mkpath(iconDir);
    }

    return dir.filePath(QString("%1/%2%3").arg(iconDir, sha256, extensionByContentType(contentType)));
}

void ResourceMgr::DownloadCurrentUserIcon(const QJsonObject &icon, bool enableTokenRefresh)
{
    const int resourceId = icon.value("resourceId").toInt();
    const int version = icon.value("version").toInt();
    const QString sha256 = icon.value("sha256").toString();
    const QString contentType = icon.value("contentType").toString();
    const int userId = UserMgr::GetInstance()->GetUserId();
    if (resourceId <= 0 || userId <= 0 || sha256.isEmpty()) {
        emit sig_resource_error(kDefaultError);
        return;
    }

    const QString token = UserMgr::GetInstance()->GetUserToken();
    _httpCore.Get(kUser_IconDownload, HttpCore::BearerHeaders(token), [this, icon, resourceId, userId, sha256, version, contentType, enableTokenRefresh](const HttpRawResult &result) {
        if (result.httpStatusCode == HttpUnauthorizedStatusCode && enableTokenRefresh) {
            TokenRefresher::GetInstance()->RefreshAccessToken([this, icon](bool success, QJsonObject user) {
                Q_UNUSED(user)
                if (!success) {
                    emit sig_resource_error(kLoginExpiredError);
                    return;
                }

                DownloadCurrentUserIcon(icon, false);
            });
            return;
        }

        if (!result.networkOk || result.httpStatusCode != HttpSuccessStatusCode) {
            emit sig_resource_error(kDefaultError);
            return;
        }

        const QByteArray data = result.body;
        const QString localPath = BuildIconLocalPath(userId, sha256, contentType);
        QFile file(localPath);
        if (!file.open(QIODevice::WriteOnly)) {
            emit sig_resource_error(kDefaultError);
            return;
        }

        file.write(data);
        file.close();

        SaveLocalResource(resourceId, userId, sha256, version, localPath, contentType, data.size());
        emit sig_icon_cache_changed(localFileUrl(localPath));
    });
}

void ResourceMgr::CacheUploadedIcon(const QJsonObject &icon, const QString &sourcePath)
{
    const int resourceId = icon.value("resourceId").toInt();
    const int version = icon.value("version").toInt();
    const QString sha256 = icon.value("sha256").toString();
    const QString contentType = icon.value("contentType").toString();
    const int userId = UserMgr::GetInstance()->GetUserId();
    if (resourceId <= 0 || userId <= 0 || sha256.isEmpty()) {
        emit sig_resource_error(QStringLiteral("图标上传回包格式错误"));
        return;
    }

    const QString localPath = BuildIconLocalPath(userId, sha256, contentType);
    if (QFileInfo(sourcePath).absoluteFilePath() != QFileInfo(localPath).absoluteFilePath()) {
        QFile::remove(localPath);
        if (!QFile::copy(sourcePath, localPath)) {
            emit sig_resource_error(QStringLiteral("图标缓存保存失败"));
            return;
        }
    }

    const qint64 sizeBytes = QFileInfo(localPath).size();
    SaveLocalResource(resourceId, userId, sha256, version, localPath, contentType, sizeBytes);
    emit sig_icon_cache_changed(localFileUrl(localPath));
}
