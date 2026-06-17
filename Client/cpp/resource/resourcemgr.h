// resourcemgr.h声明客户端资源管理模块，负责图标、音频等资源的上传、下载和本地缓存
#ifndef RESOURCEMGR_H
#define RESOURCEMGR_H

#include "../network/httpcore.h"

#include <QJsonObject>
#include <QObject>
#include <QString>

// ResourceMgr封装用户图标等资源的网络同步和SQLite缓存
class ResourceMgr : public QObject
{
    Q_OBJECT
public:
    explicit ResourceMgr(QObject *parent = nullptr);

    /*
     * UploadCurrentUserIcon上传当前用户图标
     * @param filePath 本地图标文件路径或fileURL
     */
    Q_INVOKABLE void UploadCurrentUserIcon(const QString &filePath);

    /*
     * SyncCurrentUserIcon根据登录回包同步当前用户图标缓存
     * @param icon 图标资源元信息
     */
    void SyncCurrentUserIcon(const QJsonObject &icon);

signals:
    // 当前用户图标缓存更新完成后通知QML刷新图标显示
    void sig_icon_cache_changed(QString localPath);
    // 当前用户图标上传成功
    void sig_icon_upload_success();
    // 资源同步失败时发出错误
    void sig_resource_error(QString message);

private:
    /*
     * FindLocalResourcePath查询本地资源缓存路径
     * @param resourceId 服务端资源ID
     * @param sha256 服务端资源SHA256
     */
    QString FindLocalResourcePath(int resourceId, const QString &sha256) const;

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
    void SaveLocalResource(int resourceId, int userId, const QString &sha256, int version, const QString &localPath, const QString &contentType, qint64 sizeBytes);

    /*
     * BuildIconLocalPath生成图标本地缓存路径
     * @param userId 用户ID
     * @param sha256 服务端资源SHA256
     * @param contentType MIME类型
     */
    QString BuildIconLocalPath(int userId, const QString &sha256, const QString &contentType) const;

    /*
     * DownloadCurrentUserIcon下载当前登录用户图标
     * @param icon 图标资源元信息
     * @param enableTokenRefresh 是否允许401后刷新令牌并重试
     */
    void DownloadCurrentUserIcon(const QJsonObject &icon, bool enableTokenRefresh = true);

    /*
     * SendIconUploadRequest发送当前用户图标上传请求
     * @param localPath 本地图标文件路径
     * @param enableTokenRefresh 是否允许401后刷新令牌并重试
     */
    void SendIconUploadRequest(const QString &localPath, bool enableTokenRefresh);

    /*
     * CacheUploadedIcon缓存刚上传成功的图标
     * @param icon 图标资源元信息
     * @param sourcePath 本地原始文件路径
     */
    void CacheUploadedIcon(const QJsonObject &icon, const QString &sourcePath);

    HttpCore _httpCore; // 资源模块独立使用的HTTP基础请求器
};

#endif // RESOURCEMGR_H
