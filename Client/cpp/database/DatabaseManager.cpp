#include "DatabaseManager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QStringList>
#include <stdexcept>

namespace {
constexpr const char *kDatabaseName = "WordBank.db";
constexpr const char *kSeedAlias = "seedpkg";

QString findConfigPath()
{
    const QDir appDir(QCoreApplication::applicationDirPath());
    const QDir currentDir(QDir::currentPath());
    const QStringList candidates = {
        appDir.filePath("config.ini"),
        appDir.filePath("../config.ini"),
        currentDir.filePath("config.ini"),
        ":/WordGame/config.ini",
        ":/config.ini"
    };

    for (const QString &candidate : candidates) {
        if (QFile::exists(candidate)) {
            return candidate;
        }
    }

    return currentDir.filePath("config.ini");
}

QString resolveConfigRelativePath(const QString &configPath, const QString &path)
{
    const QFileInfo pathInfo(path);
    if (pathInfo.isAbsolute()) {
        return QDir::cleanPath(path);
    }

    if (configPath.startsWith(":/")) {
        return QDir(QCoreApplication::applicationDirPath()).filePath(path);
    }

    return QDir(QFileInfo(configPath).absolutePath()).filePath(path);
}

QString resolveDatabasePath()
{
    const QString configPath = findConfigPath();
    QSettings settings(configPath, QSettings::IniFormat);

    QString databasePath = settings.value("Database/Path").toString().trimmed();
    if (!databasePath.isEmpty()) {
        databasePath = resolveConfigRelativePath(configPath, databasePath);
        QDir databaseDir(QFileInfo(databasePath).absolutePath());
        if (!databaseDir.exists() && !databaseDir.mkpath(".")) {
            qCritical() << "Failed to create database directory:" << databaseDir.absolutePath();
            return QString();
        }
        return QFileInfo(databasePath).absoluteFilePath();
    }

    QString dataDirPath = settings.value("Database/Directory").toString().trimmed();
    if (!dataDirPath.isEmpty()) {
        dataDirPath = resolveConfigRelativePath(configPath, dataDirPath);
    } else {
        dataDirPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        if (dataDirPath.isEmpty()) {
            dataDirPath = QCoreApplication::applicationDirPath() + "/Data";
        }
    }

    QDir dataDir(dataDirPath);
    if (!dataDir.exists() && !dataDir.mkpath(".")) {
        qCritical() << "Failed to create database data directory:" << dataDirPath;
        return QString();
    }

    const QString runtimeDatabasePath = dataDir.filePath(kDatabaseName);
    return QFileInfo(runtimeDatabasePath).absoluteFilePath();
}

QString packagedFilePath(const QString &relativePath)
{
    const QDir appDir(QCoreApplication::applicationDirPath());
    const QDir currentDir(QDir::currentPath());
    const QStringList candidates = {
        appDir.filePath(relativePath),
        appDir.filePath("../" + relativePath),
        currentDir.filePath(relativePath)
    };

    for (const QString &candidate : candidates) {
        const QFileInfo info(candidate);
        if (info.exists() && info.isFile()) {
            return info.absoluteFilePath();
        }
    }

    return QString();
}

QString sqlLiteral(QString value)
{
    value.replace("'", "''");
    return "'" + value + "'";
}

QStringList splitSqlStatements(const QString &script)
{
    QStringList statements;
    QString current;
    bool inSingleQuote = false;
    bool inDoubleQuote = false;

    for (int i = 0; i < script.size(); ++i) {
        const QChar ch = script.at(i);

        if (ch == '\'' && !inDoubleQuote) {
            current.append(ch);
            if (inSingleQuote && i + 1 < script.size() && script.at(i + 1) == '\'') {
                current.append(script.at(++i));
                continue;
            }
            inSingleQuote = !inSingleQuote;
            continue;
        }

        if (ch == '"' && !inSingleQuote) {
            current.append(ch);
            if (inDoubleQuote && i + 1 < script.size() && script.at(i + 1) == '"') {
                current.append(script.at(++i));
                continue;
            }
            inDoubleQuote = !inDoubleQuote;
            continue;
        }

        if (ch == ';' && !inSingleQuote && !inDoubleQuote) {
            const QString statement = current.trimmed();
            if (!statement.isEmpty()) {
                statements.append(statement);
            }
            current.clear();
            continue;
        }

        current.append(ch);
    }

    const QString statement = current.trimmed();
    if (!statement.isEmpty()) {
        statements.append(statement);
    }

    return statements;
}

bool execSchemaSql(QSqlDatabase &db, const QString &sql)
{
    QSqlQuery query(db);
    if (!query.exec(sql)) {
        qCritical() << "Failed to execute schema SQL:" << query.lastError() << sql;
        return false;
    }

    return true;
}

bool execSqlFile(QSqlDatabase &db, const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qCritical() << "Failed to open migration file:" << filePath << file.errorString();
        return false;
    }

    const QString script = QString::fromUtf8(file.readAll());
    const QStringList statements = splitSqlStatements(script);
    for (const QString &statement : statements) {
        if (!execSchemaSql(db, statement)) {
            qCritical() << "Failed migration file:" << filePath;
            return false;
        }
    }

    return true;
}

bool columnExists(QSqlDatabase &db, const QString &table, const QString &column)
{
    QSqlQuery query(db);
    if (!query.exec(QString("PRAGMA table_info(%1)").arg(table))) {
        qCritical() << "Failed to inspect table columns:" << table << query.lastError();
        return false;
    }

    while (query.next()) {
        if (query.value("name").toString() == column) {
            return true;
        }
    }

    return false;
}

bool ensureColumn(QSqlDatabase &db, const QString &table, const QString &column, const QString &definition)
{
    if (columnExists(db, table, column)) {
        return true;
    }

    return execSchemaSql(db, QString("ALTER TABLE %1 ADD COLUMN %2 %3").arg(table, column, definition));
}

int localMetaInt(QSqlDatabase &db, const QString &key, int fallback)
{
    QSqlQuery query(db);
    query.prepare("SELECT value FROM local_meta WHERE key = ?");
    query.addBindValue(key);
    if (!query.exec()) {
        qWarning() << "Failed to read local_meta:" << key << query.lastError();
        return fallback;
    }

    if (!query.next()) {
        return fallback;
    }

    bool ok = false;
    const int value = query.value(0).toString().toInt(&ok);
    return ok ? value : fallback;
}

bool setLocalMeta(QSqlDatabase &db, const QString &key, const QString &value)
{
    QSqlQuery query(db);
    query.prepare(R"SQL(
        INSERT OR REPLACE INTO local_meta (key, value, updated_at)
        VALUES (?, ?, CURRENT_TIMESTAMP)
    )SQL");
    query.addBindValue(key);
    query.addBindValue(value);
    if (!query.exec()) {
        qCritical() << "Failed to update local_meta:" << key << query.lastError();
        return false;
    }

    return true;
}
}

DatabaseManager::DatabaseManager()
{
    if (!initDatabase()) {
        throw std::runtime_error(
            "Database connection failed: " + db.lastError().text().toStdString());
    }
}

DatabaseManager::~DatabaseManager()
{
    if (db.isOpen()) {
        db.close();
    }
}

bool DatabaseManager::initDatabase()
{
    if (QSqlDatabase::contains("qt_sql_default_connection")) {
        db = QSqlDatabase::database("qt_sql_default_connection");
    } else {
        db = QSqlDatabase::addDatabase("QSQLITE");

        const QString databasePath = resolveDatabasePath();
        if (databasePath.isEmpty()) {
            return false;
        }

        db.setDatabaseName(databasePath);
    }

    if (!db.open()) {
        qCritical() << "Error: failed to open database:" << db.lastError().text();
        return false;
    }

    qDebug() << "Database connected:" << db.databaseName();
    if (!runPackagedMigrations()) {
        return false;
    }

    if (!initSchema()) {
        return false;
    }

    if (!migrateLegacyData()) {
        return false;
    }

    return importPackagedSeed();
}

bool DatabaseManager::runPackagedMigrations()
{
    const QStringList migrationFiles = {
        "local_meta.sql",
        "books.sql",
        "words.sql",
        "book_words.sql",
        "user_word_books.sql",
        "user_book_word_changes.sql",
        "local_user_sync_state.sql"
    };

    if (!db.transaction()) {
        qCritical() << "Failed to start migration transaction:" << db.lastError();
        return false;
    }

    for (const QString &fileName : migrationFiles) {
        const QString filePath = packagedFilePath("migrations/" + fileName);
        if (filePath.isEmpty()) {
            qCritical() << "Packaged migration file was not found:" << fileName;
            db.rollback();
            return false;
        }

        if (!execSqlFile(db, filePath)) {
            db.rollback();
            return false;
        }
    }

    if (!setLocalMeta(db, "client_schema_version", "1")) {
        db.rollback();
        return false;
    }

    if (!db.commit()) {
        qCritical() << "Failed to commit migration transaction:" << db.lastError();
        return false;
    }

    return true;
}

bool DatabaseManager::initSchema()
{
    if (!execSchemaSql(db, R"SQL(
        CREATE TABLE IF NOT EXISTS local_meta (
            key TEXT PRIMARY KEY,
            value TEXT NOT NULL,
            updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
        )
    )SQL")) {
        return false;
    }

    if (!ensureColumn(db, "books", "owner_user_id", "INTEGER NOT NULL DEFAULT 0")
        || !ensureColumn(db, "books", "is_system", "INTEGER NOT NULL DEFAULT 0")
        || !ensureColumn(db, "books", "allow_update", "INTEGER NOT NULL DEFAULT 1")
        || !ensureColumn(db, "books", "allow_delete", "INTEGER NOT NULL DEFAULT 1")) {
        return false;
    }

    if (!ensureColumn(db, "local_user_sync_state", "last_upload_sync_at", "TEXT")) {
        return false;
    }

    if (!execSchemaSql(db, R"SQL(
        UPDATE books
        SET server_book_id = NULL,
            owner_user_id = 0,
            source_type = 2,
            allow_update = 0,
            allow_delete = 0,
            updated_at = CURRENT_TIMESTAMP
        WHERE is_system = 1
    )SQL")) {
        return false;
    }

    if (!execSchemaSql(db, R"SQL(
        CREATE TABLE IF NOT EXISTS local_sync_changes (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            user_id INTEGER NOT NULL DEFAULT 0,
            change_type TEXT NOT NULL,
            local_book_id INTEGER NOT NULL DEFAULT 0,
            server_book_id INTEGER NOT NULL DEFAULT 0,
            local_word_id INTEGER NOT NULL DEFAULT 0,
            server_word_id INTEGER NOT NULL DEFAULT 0,
            translate TEXT NOT NULL DEFAULT '',
            status INTEGER NOT NULL DEFAULT 0,
            created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
            updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
            uploaded_at TEXT
        )
    )SQL")) {
        return false;
    }

    if (!execSchemaSql(db, "CREATE INDEX IF NOT EXISTS idx_local_sync_changes_user_status ON local_sync_changes(user_id, status, id)")) {
        return false;
    }

    if (!execSchemaSql(db, R"SQL(
        CREATE TABLE IF NOT EXISTS local_resources (
            resource_id INTEGER PRIMARY KEY,
            owner_user_id INTEGER NOT NULL DEFAULT 0,
            resource_type TEXT NOT NULL,
            sha256 TEXT NOT NULL,
            version INTEGER NOT NULL DEFAULT 1,
            local_path TEXT NOT NULL,
            content_type TEXT NOT NULL DEFAULT '',
            size_bytes INTEGER NOT NULL DEFAULT 0,
            created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
            updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
        )
    )SQL")) {
        return false;
    }

    return execSchemaSql(db, "CREATE INDEX IF NOT EXISTS idx_local_resources_owner_type ON local_resources(owner_user_id, resource_type)");
}

bool DatabaseManager::migrateLegacyData()
{
    QSqlQuery checkBooks(db);
    if (!checkBooks.exec("SELECT name FROM sqlite_master WHERE type = 'table' AND name = 'Books'")) {
        qCritical() << "Failed to inspect legacy Books table:" << checkBooks.lastError();
        return false;
    }
    if (!checkBooks.next()) {
        return true;
    }

    QSqlQuery checkWords(db);
    if (!checkWords.exec("SELECT name FROM sqlite_master WHERE type = 'table' AND name = 'Words'")) {
        qCritical() << "Failed to inspect legacy Words table:" << checkWords.lastError();
        return false;
    }
    const bool hasLegacyWords = checkWords.next();

    if (!db.transaction()) {
        qCritical() << "Failed to start legacy migration transaction:" << db.lastError();
        return false;
    }

    const QString legacyBookSql = hasLegacyWords ? QStringLiteral(R"SQL(
        INSERT OR IGNORE INTO books (id, owner_user_id, source_type, title, description, category, version, word_count, status, created_at, updated_at)
        SELECT b.id, 0, 1, b.title, COALESCE(b.description, ''), COALESCE(b.category, 1), COALESCE(b.version, 1),
               (SELECT COUNT(*) FROM Words w WHERE w.book_id = b.id), 1, CURRENT_TIMESTAMP, CURRENT_TIMESTAMP
        FROM Books b
    )SQL") : QStringLiteral(R"SQL(
        INSERT OR IGNORE INTO books (id, owner_user_id, source_type, title, description, category, version, word_count, status, created_at, updated_at)
        SELECT b.id, 0, 1, b.title, COALESCE(b.description, ''), COALESCE(b.category, 1), COALESCE(b.version, 1),
               0, 1, CURRENT_TIMESTAMP, CURRENT_TIMESTAMP
        FROM Books b
    )SQL");

    if (!execSchemaSql(db, legacyBookSql)) {
        db.rollback();
        return false;
    }

    if (hasLegacyWords) {
        if (!execSchemaSql(db, R"SQL(
            INSERT OR IGNORE INTO words (word)
            SELECT DISTINCT word
            FROM Words
            WHERE word IS NOT NULL AND word != ''
        )SQL")) {
            db.rollback();
            return false;
        }

        if (!execSchemaSql(db, R"SQL(
            INSERT OR IGNORE INTO book_words (book_id, word_id, translate, sort_order)
            SELECT old_words.book_id, words.id, COALESCE(old_words.translate, ''), old_words.id
            FROM Words old_words
            INNER JOIN words ON words.word = old_words.word
            WHERE old_words.word IS NOT NULL AND old_words.word != ''
        )SQL")) {
            db.rollback();
            return false;
        }
    }

    if (!db.commit()) {
        qCritical() << "Failed to commit legacy migration transaction:" << db.lastError();
        return false;
    }

    return true;
}

bool DatabaseManager::importPackagedSeed()
{
    const QString seedPath = packagedFilePath("seeds/book_seed.db");
    if (seedPath.isEmpty()) {
        qWarning() << "Packaged seed database was not found; startup continues without built-in books.";
        return true;
    }

    if (!execSchemaSql(db, QString("ATTACH DATABASE %1 AS %2").arg(sqlLiteral(seedPath), kSeedAlias))) {
        return false;
    }

    QSqlQuery versionQuery(db);
    if (!versionQuery.exec(QString("SELECT COALESCE(MAX(version), 1) FROM %1.seed_books").arg(kSeedAlias))
        || !versionQuery.next()) {
        qCritical() << "Failed to read packaged seed version:" << versionQuery.lastError();
        execSchemaSql(db, QString("DETACH DATABASE %1").arg(kSeedAlias));
        return false;
    }

    int packagedVersion = versionQuery.value(0).toInt();
    if (packagedVersion <= 0) {
        packagedVersion = 1;
    }
    versionQuery.finish();

    const int currentVersion = localMetaInt(db, "book_seed_version", 0);
    if (currentVersion >= packagedVersion) {
        return execSchemaSql(db, QString("DETACH DATABASE %1").arg(kSeedAlias));
    }

    if (!db.transaction()) {
        qCritical() << "Failed to start seed import transaction:" << db.lastError();
        execSchemaSql(db, QString("DETACH DATABASE %1").arg(kSeedAlias));
        return false;
    }

    const QString insertBooksSql = QString(R"SQL(
        INSERT OR IGNORE INTO books (
            server_book_id, owner_user_id, source_type, title, description, category,
            language, version, word_count, status, is_system, allow_update, allow_delete,
            created_at, updated_at
        )
        SELECT
            NULL, 0, 2, title, description, category, language, version,
            CASE
                WHEN word_count > 0 THEN word_count
                ELSE (SELECT COUNT(*) FROM %1.seed_book_words WHERE book_id = seed_books.id AND status = 1)
            END,
            status, 1, 0, 0, CURRENT_TIMESTAMP, CURRENT_TIMESTAMP
        FROM %1.seed_books
        WHERE NOT EXISTS (
            SELECT 1
            FROM books existing
            WHERE existing.is_system = 1
              AND existing.title = seed_books.title
        )
    )SQL").arg(kSeedAlias);

    const QString insertWordsSql = QString(R"SQL(
        INSERT OR IGNORE INTO words (server_word_id, word, phonetic, audio, created_at, updated_at)
        SELECT NULL, word, phonetic, audio, CURRENT_TIMESTAMP, CURRENT_TIMESTAMP
        FROM %1.seed_words
    )SQL").arg(kSeedAlias);

    const QString insertBookWordsSql = QString(R"SQL(
        INSERT OR IGNORE INTO book_words (book_id, word_id, translate, sort_order, status, created_at, updated_at)
        SELECT b.id, w.id, sbw.translate, sbw.sort_order, sbw.status, CURRENT_TIMESTAMP, CURRENT_TIMESTAMP
        FROM %1.seed_book_words sbw
        INNER JOIN %1.seed_books sb ON sb.id = sbw.book_id
        INNER JOIN %1.seed_words sw ON sw.id = sbw.word_id
        INNER JOIN books b ON b.owner_user_id = 0 AND b.is_system = 1 AND b.title = sb.title
        INNER JOIN words w ON w.word = sw.word
        WHERE b.is_system = 1
    )SQL").arg(kSeedAlias);

    const QStringList seedSqlList = {
        insertBooksSql,
        insertWordsSql,
        insertBookWordsSql
    };

    for (const QString &sql : seedSqlList) {
        if (!execSchemaSql(db, sql)) {
            db.rollback();
            execSchemaSql(db, QString("DETACH DATABASE %1").arg(kSeedAlias));
            return false;
        }
    }

    if (!setLocalMeta(db, "book_seed_version", QString::number(packagedVersion))) {
        db.rollback();
        execSchemaSql(db, QString("DETACH DATABASE %1").arg(kSeedAlias));
        return false;
    }

    if (!db.commit()) {
        qCritical() << "Failed to commit seed import transaction:" << db.lastError();
        execSchemaSql(db, QString("DETACH DATABASE %1").arg(kSeedAlias));
        return false;
    }

    return execSchemaSql(db, QString("DETACH DATABASE %1").arg(kSeedAlias));
}
