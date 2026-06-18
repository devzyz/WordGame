#ifndef RESOURCEDAO_H
#define RESOURCEDAO_H

#include <QString>

class ResourceDao
{
public:
    QString findLocalResourcePath(int resourceId, const QString &sha256) const;
    bool saveLocalResource(int resourceId, int userId, const QString &resourceType, const QString &sha256, int version, const QString &localPath, const QString &contentType, qint64 sizeBytes) const;
};

#endif // RESOURCEDAO_H
