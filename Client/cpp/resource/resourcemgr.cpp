// resourcemgr.cpp实现客户端资源管理模块，将资源网络请求、缓存路径和SQLite缓存记录封装在C++层
#include "resourcemgr.h"

#include "../auth/tokenrefresher.h"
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
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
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

/*
 * cacheRootPath获取客户端资源缓存根目录
 */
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

/*
 * extensionByContentType根据MIME类型获取文件扩展名
 * @param contentType MIME类型
 */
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

/*
 * localFileUrl将本地文件路径转换为QML可显示的fileURL
 * @param localPath 本地文件路径
 */
QString localFileUrl(const QString &localPath)
{
    return QUrl::fromLocalFile(localPath).toString();
}
}

/*
 * ResourceMgr初始化资源管理器
 * @param parent 父对象
 */
ResourceMgr::ResourceMgr(QObject *parent)
    : QObject(parent)
{
}

/*
 * UploadCurrentUserIcon上传当前用户图标
 * @param filePath 本地图标文件路径或fileURL
 */
void ResourceMgr::UploadCurrentUserIcon(const QString &filePath)
{
    if (UserMgr::GetInstance()->GetUserId() <= 0 || UserMgr::GetInstance()->GetUserToken().isEmpty()) {
        emit sig_resource_error("请先登录");
        return;
    }

    QString localPath = filePath;
    const QUrl fileUrl(filePath);
    if (fileUrl.isLocalFile()) {
        // QMLFileDialog返回fileURL，C++文件接口需要转换成本地路径
        localPath = fileUrl.toLocalFile();
    }

    QFileInfo fileInfo(localPath);
    if (!fileInfo.exists() || !fileInfo.isFile()) {
        emit sig_resource_error("图标文件不存在");
        return;
    }

    SendIconUploadRequest(fileInfo.absoluteFilePath(), true);
}

/*
 * SendIconUploadRequest发送当前用户图标上传请求
 * @param localPath 本地图标文件路径
 * @param enableTokenRefresh 是否允许401后刷新令牌并重试
 */
void ResourceMgr::SendIconUploadRequest(const QString &localPath, bool enableTokenRefresh)
{
    const QString token = UserMgr::GetInstance()->GetUserToken();
    if (token.isEmpty()) {
        emit sig_resource_error("请先登录");
        return;
    }

    QFileInfo fileInfo(localPath);
    if (!fileInfo.exists() || !fileInfo.isFile()) {
        emit sig_resource_error("图标文件不存在");
        return;
    }

    QFile *file = new QFile(fileInfo.absoluteFilePath());
    if (!file->open(QIODevice::ReadOnly)) {
        delete file;
        emit sig_resource_error("图标文件打开失败");
        return;
    }

    QHttpMultiPart *multiPart = new QHttpMultiPart(QHttpMultiPart::FormDataType);
    QHttpPart filePart;
    // 服务端资源上传接口约定字段名为file，后续音频等资源也可以沿用该形式
    filePart.setHeader(QNetworkRequest::ContentDispositionHeader, QVariant(QString("form-data; name=\"file\"; filename=\"%1\"").arg(fileInfo.fileName())));
    filePart.setHeader(QNetworkRequest::ContentTypeHeader, QVariant("application/octet-stream"));
    filePart.setBodyDevice(file);
    file->setParent(multiPart);
    multiPart->append(filePart);

    _httpCore.PostMultipart(kUser_IconUpload, multiPart, HttpCore::BearerHeaders(token), [this, localPath, enableTokenRefresh](const HttpRawResult &result) {
        if (result.httpStatusCode == HttpUnauthorizedStatusCode && enableTokenRefresh) {
            // 访问令牌过期时先刷新，再重新打开文件并重试上传一次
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
            emit sig_resource_error("图标上传失败");
            return;
        }

        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(result.body, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            emit sig_resource_error("图标上传回包格式错误");
            return;
        }

        const QJsonObject response = document.object();
        if (response.value("code").toInt() != 0 || !response.value("data").isObject()) {
            emit sig_resource_error(response.value("message").toString("图标上传失败"));
            return;
        }

        const QJsonObject data = response.value("data").toObject();
        const QJsonObject icon = data.value("icon").isObject() ? data.value("icon").toObject() : QJsonObject();
        // 上传成功后复用本地原文件生成缓存，避免马上再下载一次
        CacheUploadedIcon(icon, localPath);
        emit sig_icon_upload_success();
    });
}

/*
 * SyncCurrentUserIcon根据登录回包同步当前用户图标缓存
 * @param icon 图标资源元信息
 */
void ResourceMgr::SyncCurrentUserIcon(const QJsonObject &icon)
{
    if (icon.isEmpty()) {
        // 服务端没有图标元信息时清空QML图标路径，让界面回退到默认图标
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
        // 本地缓存命中时直接通知QML刷新，不再发起网络下载
        emit sig_icon_cache_changed(localFileUrl(localPath));
        return;
    }

    DownloadCurrentUserIcon(icon);
}

/*
 * FindLocalResourcePath查询本地资源缓存路径
 * @param resourceId 服务端资源ID
 * @param sha256 服务端资源SHA256
 */
QString ResourceMgr::FindLocalResourcePath(int resourceId, const QString &sha256) const
{
    QSqlDatabase db = QSqlDatabase::database();
    QSqlQuery query(db);
    query.prepare(R"SQL(
        SELECT local_path
        FROM local_resources
        WHERE resource_id = :resource_id AND sha256 = :sha256
    )SQL");
    query.bindValue(":resource_id", resourceId);
    query.bindValue(":sha256", sha256);
    if (!query.exec()) {
        qWarning() << "查询本地资源缓存失败:" << query.lastError();
        return "";
    }

    if (!query.next()) {
        return "";
    }

    return query.value("local_path").toString();
}

/*
 * SaveLocalResource保存本地资源缓存记录
 * @param resourceId 服务端资源ID
 * @param userId 用户ID
 * @param sha256 服务端资源SHA256
 * @param version 资源版本
 * @param localPath 本地文件路径
 * @param contentType MIME类型
 * @param sizeBytes 文件大小
 */
void ResourceMgr::SaveLocalResource(int resourceId, int userId, const QString &sha256, int version, const QString &localPath, const QString &contentType, qint64 sizeBytes)
{
    QSqlDatabase db = QSqlDatabase::database();
    QSqlQuery query(db);
    query.prepare(R"SQL(
        INSERT INTO local_resources (
            resource_id, owner_user_id, resource_type, sha256, version,
            local_path, content_type, size_bytes, updated_at
        )
        VALUES (
            :resource_id, :owner_user_id, :resource_type, :sha256, :version,
            :local_path, :content_type, :size_bytes, CURRENT_TIMESTAMP
        )
        ON CONFLICT(resource_id) DO UPDATE SET
            owner_user_id = excluded.owner_user_id,
            resource_type = excluded.resource_type,
            sha256 = excluded.sha256,
            version = excluded.version,
            local_path = excluded.local_path,
            content_type = excluded.content_type,
            size_bytes = excluded.size_bytes,
            updated_at = CURRENT_TIMESTAMP
    )SQL");
    query.bindValue(":resource_id", resourceId);
    query.bindValue(":owner_user_id", userId);
    query.bindValue(":resource_type", kIconType);
    query.bindValue(":sha256", sha256);
    query.bindValue(":version", version);
    query.bindValue(":local_path", localPath);
    query.bindValue(":content_type", contentType);
    query.bindValue(":size_bytes", sizeBytes);

    if (!query.exec()) {
        qWarning() << "保存本地资源缓存失败:" << query.lastError();
    }
}

/*
 * BuildIconLocalPath生成图标本地缓存路径
 * @param userId 用户ID
 * @param sha256 服务端资源SHA256
 * @param contentType MIME类型
 */
QString ResourceMgr::BuildIconLocalPath(int userId, const QString &sha256, const QString &contentType) const
{
    QDir dir(cacheRootPath());
    const QString iconDir = QString("icon/%1").arg(userId);
    if (!dir.exists(iconDir)) {
        dir.mkpath(iconDir);
    }

    return dir.filePath(QString("%1/%2%3").arg(iconDir, sha256, extensionByContentType(contentType)));
}

/*
 * DownloadCurrentUserIcon下载当前登录用户图标
 * @param icon 图标资源元信息
 */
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
    // 图标是用户私有资源，下载时必须携带JWT
    _httpCore.Get(kUser_IconDownload, HttpCore::BearerHeaders(token), [this, icon, resourceId, userId, sha256, version, contentType, enableTokenRefresh](const HttpRawResult &result) {
        if (result.httpStatusCode == HttpUnauthorizedStatusCode && enableTokenRefresh) {
            // 图标下载同样走双Token刷新，刷新成功后只重试一次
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

        // 下载成功后先落地文件，再写入SQLite缓存元信息
        SaveLocalResource(resourceId, userId, sha256, version, localPath, contentType, data.size());
        emit sig_icon_cache_changed(localFileUrl(localPath));
    });
}

/*
 * CacheUploadedIcon缓存刚上传成功的图标
 * @param icon 图标资源元信息
 * @param sourcePath 本地原始文件路径
 */
void ResourceMgr::CacheUploadedIcon(const QJsonObject &icon, const QString &sourcePath)
{
    const int resourceId = icon.value("resourceId").toInt();
    const int version = icon.value("version").toInt();
    const QString sha256 = icon.value("sha256").toString();
    const QString contentType = icon.value("contentType").toString();
    const int userId = UserMgr::GetInstance()->GetUserId();
    if (resourceId <= 0 || userId <= 0 || sha256.isEmpty()) {
        emit sig_resource_error("图标上传回包格式错误");
        return;
    }

    const QString localPath = BuildIconLocalPath(userId, sha256, contentType);
    if (QFileInfo(sourcePath).absoluteFilePath() != QFileInfo(localPath).absoluteFilePath()) {
        // 上传源文件不在缓存目录时复制一份到统一资源缓存目录
        QFile::remove(localPath);
        if (!QFile::copy(sourcePath, localPath)) {
            emit sig_resource_error("图标缓存保存失败");
            return;
        }
    }

    const qint64 sizeBytes = QFileInfo(localPath).size();
    SaveLocalResource(resourceId, userId, sha256, version, localPath, contentType, sizeBytes);
    emit sig_icon_cache_changed(localFileUrl(localPath));
}
