#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QSqlDatabase>
#include <QSqlError>
#include <QDebug>

class DatabaseManager {
public:
    explicit DatabaseManager();
    ~DatabaseManager();

    // 初始化数据库连接
    bool initDatabase();

private:
    bool initSchema();
    bool runPackagedMigrations();
    bool importPackagedSeed();
    bool migrateLegacyData();

    QSqlDatabase db;
};
#endif // DATABASEMANAGER_H
