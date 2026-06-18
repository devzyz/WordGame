#include "ResourceDao.h"

#include <QDebug>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>

QString ResourceDao::findLocalResourcePath(int resourceId, const QString &sha256) const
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

bool ResourceDao::saveLocalResource(int resourceId, int userId, const QString &resourceType, const QString &sha256, int version, const QString &localPath, const QString &contentType, qint64 sizeBytes) const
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
    query.bindValue(":resource_type", resourceType);
    query.bindValue(":sha256", sha256);
    query.bindValue(":version", version);
    query.bindValue(":local_path", localPath);
    query.bindValue(":content_type", contentType);
    query.bindValue(":size_bytes", sizeBytes);

    if (!query.exec()) {
        qWarning() << "保存本地资源缓存失败:" << query.lastError();
        return false;
    }

    return true;
}
