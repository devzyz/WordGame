#ifndef RESOURCEMGR_H
#define RESOURCEMGR_H

#include "../network/httpcore.h"

#include <QJsonObject>
#include <QObject>
#include <QString>

class ResourceMgr : public QObject
{
    Q_OBJECT

public:
    explicit ResourceMgr(QObject *parent = nullptr);

    Q_INVOKABLE void UploadCurrentUserIcon(const QString &filePath);
    void SyncCurrentUserIcon(const QJsonObject &icon);

signals:
    void sig_icon_cache_changed(QString localPath);
    void sig_icon_upload_success();
    void sig_resource_error(QString message);

private:
    QString FindLocalResourcePath(int resourceId, const QString &sha256) const;
    void SaveLocalResource(int resourceId, int userId, const QString &sha256, int version, const QString &localPath, const QString &contentType, qint64 sizeBytes);
    QString BuildIconLocalPath(int userId, const QString &sha256, const QString &contentType) const;
    void DownloadCurrentUserIcon(const QJsonObject &icon, bool enableTokenRefresh = true);
    void SendIconUploadRequest(const QString &localPath, bool enableTokenRefresh);
    void CacheUploadedIcon(const QJsonObject &icon, const QString &sourcePath);

    HttpCore _httpCore;
};

#endif // RESOURCEMGR_H
