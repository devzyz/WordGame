#include "BooksDao.h"

#include <QDebug>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>

QVariantList BooksDao::getAllBooks(int ownerUserId) const
{
    QVariantList list;

    if (!QSqlDatabase::database().isOpen()) {
        qDebug() << "Failed to read books: database is not open";
        return list;
    }

    QSqlQuery query(QSqlDatabase::database());
    query.prepare(R"SQL(
        select id, server_book_id, owner_user_id, source_type, title, category, version, description, is_system, allow_update, allow_delete
        from books
        where status = 1
          and (is_system = 1 or owner_user_id = :owner_user_id)
        order by is_system desc, id
    )SQL");
    query.bindValue(":owner_user_id", ownerUserId);

    if (!query.exec()) {
        qDebug() << "Failed to query books:" << query.lastError();
        return list;
    }

    while (query.next()) {
        QVariantMap bookMap;
        bookMap.insert("id", query.value("id").toInt());
        bookMap.insert("serverBookId", query.value("server_book_id").toInt());
        bookMap.insert("ownerUserId", query.value("owner_user_id").toInt());
        bookMap.insert("sourceType", query.value("source_type").toInt());
        bookMap.insert("title", query.value("title").toString());
        bookMap.insert("category", query.value("category").toInt());
        bookMap.insert("version", query.value("version").toInt());
        bookMap.insert("description", query.value("description").toString());
        bookMap.insert("isSystem", query.value("is_system").toInt());
        bookMap.insert("allowUpdate", query.value("allow_update").toInt());
        bookMap.insert("allowDelete", query.value("allow_delete").toInt());
        list.append(bookMap);
    }

    return list;
}

BooksDao::DeleteBookResult BooksDao::deleteBookById(int bookId, int ownerUserId) const
{
    DeleteBookResult result;

    if (!QSqlDatabase::database().isOpen()) {
        qDebug() << "Failed to delete book: database is not open";
        return result;
    }

    QSqlDatabase db = QSqlDatabase::database();
    QSqlQuery selectBookQuery(db);
    selectBookQuery.prepare(R"SQL(
        select server_book_id
        from books
        where id = :id
          and is_system = 0
          and owner_user_id = :owner_user_id
          and allow_delete = 1
          and status = 1
    )SQL");
    selectBookQuery.bindValue(":id", bookId);
    selectBookQuery.bindValue(":owner_user_id", ownerUserId);
    if (!selectBookQuery.exec()) {
        qDebug() << "Failed to query book before delete:" << selectBookQuery.lastError();
        return result;
    }
    if (!selectBookQuery.next()) {
        qDebug() << "Failed to delete book: book does not exist or is not deletable";
        return result;
    }

    const int serverBookId = selectBookQuery.value("server_book_id").toInt();
    if (!db.transaction()) {
        qDebug() << "Failed to start delete-book transaction:" << db.lastError();
        return result;
    }

    QSqlQuery updateBookQuery(db);
    updateBookQuery.prepare(R"SQL(
        update books
        set status = 2,
            updated_at = CURRENT_TIMESTAMP
        where id = :id
          and is_system = 0
          and owner_user_id = :owner_user_id
          and allow_delete = 1
          and status = 1
    )SQL");
    updateBookQuery.bindValue(":id", bookId);
    updateBookQuery.bindValue(":owner_user_id", ownerUserId);

    if (!updateBookQuery.exec()) {
        qDebug() << "Failed to delete book:" << updateBookQuery.lastError();
        db.rollback();
        return result;
    }

    if (updateBookQuery.numRowsAffected() <= 0) {
        qDebug() << "Failed to delete book: book does not exist or is not deletable";
        db.rollback();
        return result;
    }

    QSqlQuery updateWordsQuery(db);
    updateWordsQuery.prepare(R"SQL(
        update book_words
        set status = 2,
            updated_at = CURRENT_TIMESTAMP
        where book_id = :book_id
    )SQL");
    updateWordsQuery.bindValue(":book_id", bookId);

    if (!updateWordsQuery.exec()) {
        qDebug() << "Failed to delete book words:" << updateWordsQuery.lastError();
        db.rollback();
        return result;
    }

    if (!db.commit()) {
        qDebug() << "Failed to commit delete-book transaction:" << db.lastError();
        return result;
    }

    result.success = true;
    result.serverBookId = serverBookId;
    return result;
}

QVariantMap BooksDao::queryLocalOfficialBook(int serverBookId, int ownerUserId) const
{
    QVariantMap result;
    result.insert("exists", false);
    result.insert("version", 0);
    result.insert("isSystem", false);
    result.insert("allowUpdate", true);
    result.insert("allowDelete", true);

    QSqlQuery query(QSqlDatabase::database());
    query.prepare(R"SQL(
        select id, version, is_system, allow_update, allow_delete
        from books
        where server_book_id = :server_book_id
          and status = 1
          and (is_system = 1 or owner_user_id = :owner_user_id)
        order by is_system desc, id
        limit 1
    )SQL");
    query.bindValue(":server_book_id", serverBookId);
    query.bindValue(":owner_user_id", ownerUserId);
    if (!query.exec()) {
        qWarning() << "Failed to query local official book:" << query.lastError();
        return result;
    }

    if (query.next()) {
        result.insert("exists", true);
        result.insert("id", query.value("id").toInt());
        result.insert("version", query.value("version").toInt());
        result.insert("isSystem", query.value("is_system").toInt() == 1);
        result.insert("allowUpdate", query.value("allow_update").toInt() == 1);
        result.insert("allowDelete", query.value("allow_delete").toInt() == 1);
    }

    return result;
}

int BooksDao::upsertBookShell(const QJsonObject &book, int ownerUserId) const
{
    const int serverBookId = book.value("id").toInt();
    if (ownerUserId <= 0) {
        return 0;
    }

    QSqlDatabase db = QSqlDatabase::database();
    QSqlQuery query(db);

    query.prepare("select id from books where owner_user_id = :owner_user_id and server_book_id = :server_book_id");
    query.bindValue(":owner_user_id", ownerUserId);
    query.bindValue(":server_book_id", serverBookId);
    if (!query.exec()) {
        qWarning() << "Failed to query local book:" << query.lastError();
        return 0;
    }

    if (query.next()) {
        const int localBookId = query.value("id").toInt();
        QSqlQuery updateQuery(db);
        updateQuery.prepare(R"SQL(
            update books
            set title = :title,
                description = :description,
                category = :category,
                language = :language,
                word_count = :word_count,
                source_type = 2,
                is_system = 0,
                allow_update = 1,
                allow_delete = 1,
                status = 1,
                updated_at = CURRENT_TIMESTAMP
            where id = :id
              and owner_user_id = :owner_user_id
        )SQL");
        updateQuery.bindValue(":title", book.value("title").toString());
        updateQuery.bindValue(":description", book.value("description").toString());
        updateQuery.bindValue(":category", book.value("category").toInt());
        updateQuery.bindValue(":language", book.value("language").toString());
        updateQuery.bindValue(":word_count", book.value("wordCount").toInt());
        updateQuery.bindValue(":id", localBookId);
        updateQuery.bindValue(":owner_user_id", ownerUserId);
        if (!updateQuery.exec()) {
            qWarning() << "Failed to update local book:" << updateQuery.lastError();
            return 0;
        }

        return localBookId;
    }

    QSqlQuery insertQuery(db);
    insertQuery.prepare(R"SQL(
        insert into books (server_book_id, owner_user_id, source_type, title, description, category, language, version, word_count, status, is_system, allow_update, allow_delete, created_at, updated_at)
        values (:server_book_id, :owner_user_id, 2, :title, :description, :category, :language, 0, :word_count, 1, 0, 1, 1, CURRENT_TIMESTAMP, CURRENT_TIMESTAMP)
    )SQL");
    insertQuery.bindValue(":server_book_id", serverBookId);
    insertQuery.bindValue(":owner_user_id", ownerUserId);
    insertQuery.bindValue(":title", book.value("title").toString());
    insertQuery.bindValue(":description", book.value("description").toString());
    insertQuery.bindValue(":category", book.value("category").toInt());
    insertQuery.bindValue(":language", book.value("language").toString());
    insertQuery.bindValue(":word_count", book.value("wordCount").toInt());
    if (!insertQuery.exec()) {
        qWarning() << "Failed to insert local book:" << insertQuery.lastError();
        return 0;
    }

    return insertQuery.lastInsertId().toInt();
}

bool BooksDao::saveWordsPage(int localBookId, const QJsonArray &words, int offset) const
{
    QSqlDatabase db = QSqlDatabase::database();
    if (!db.transaction()) {
        qWarning() << "Failed to start book-word sync transaction:" << db.lastError();
        return false;
    }

    for (int index = 0; index < words.size(); ++index) {
        if (!words.at(index).isObject()) {
            db.rollback();
            return false;
        }

        const QJsonObject word = words.at(index).toObject();
        const int localWordId = ensureLocalWord(db, word);
        if (localWordId <= 0 || !upsertBookWord(db, localBookId, localWordId, word, offset + index)) {
            db.rollback();
            return false;
        }
    }

    if (!db.commit()) {
        qWarning() << "Failed to commit book-word sync transaction:" << db.lastError();
        return false;
    }

    return true;
}

bool BooksDao::finishSyncBook(int localBookId, int version, int total) const
{
    QSqlQuery query(QSqlDatabase::database());
    query.prepare(R"SQL(
        update books
        set version = :version,
            word_count = :word_count,
            status = 1,
            synced_at = CURRENT_TIMESTAMP,
            updated_at = CURRENT_TIMESTAMP
        where id = :id
    )SQL");
    query.bindValue(":version", version);
    query.bindValue(":word_count", total);
    query.bindValue(":id", localBookId);
    if (!query.exec()) {
        qWarning() << "Failed to finish book sync:" << query.lastError();
        return false;
    }

    return query.numRowsAffected() > 0;
}

bool BooksDao::updateLocalBookSyncState(int userId) const
{
    if (userId <= 0) {
        return false;
    }

    QSqlQuery query(QSqlDatabase::database());
    query.prepare(R"SQL(
        insert into local_user_sync_state (user_id, last_book_sync_at, last_upload_sync_at, created_at, updated_at)
        values (:user_id, CURRENT_TIMESTAMP, CURRENT_TIMESTAMP, CURRENT_TIMESTAMP, CURRENT_TIMESTAMP)
        on conflict(user_id)
        do update set
            last_book_sync_at = CURRENT_TIMESTAMP,
            last_upload_sync_at = CURRENT_TIMESTAMP,
            updated_at = CURRENT_TIMESTAMP
    )SQL");
    query.bindValue(":user_id", userId);
    if (!query.exec()) {
        qWarning() << "Failed to update local book sync state:" << query.lastError();
        return false;
    }

    return true;
}

bool BooksDao::hasCurrentUserLocalBooks(int userId) const
{
    if (userId <= 0) {
        return false;
    }

    QSqlQuery query(QSqlDatabase::database());
    query.prepare("select 1 from books where owner_user_id = :owner_user_id and status = 1 limit 1");
    query.bindValue(":owner_user_id", userId);
    if (!query.exec()) {
        qWarning() << "Failed to check current user local books:" << query.lastError();
        return false;
    }

    return query.next();
}

int BooksDao::ensureLocalWord(QSqlDatabase &db, const QJsonObject &word) const
{
    const int serverWordId = word.value("wordId").toInt();
    const QString wordText = word.value("word").toString();
    const QString phonetic = word.value("phonetic").toString();
    if (serverWordId <= 0 || wordText.isEmpty()) {
        return 0;
    }

    QSqlQuery query(db);
    query.prepare("select id from words where server_word_id = :server_word_id or word = :word order by server_word_id is null");
    query.bindValue(":server_word_id", serverWordId);
    query.bindValue(":word", wordText);
    if (!query.exec()) {
        qWarning() << "Failed to query local word:" << query.lastError();
        return 0;
    }

    if (query.next()) {
        const int localWordId = query.value("id").toInt();
        QSqlQuery updateQuery(db);
        updateQuery.prepare(R"SQL(
            update words
            set server_word_id = :server_word_id,
                word = :word,
                phonetic = :phonetic,
                updated_at = CURRENT_TIMESTAMP
            where id = :id
        )SQL");
        updateQuery.bindValue(":server_word_id", serverWordId);
        updateQuery.bindValue(":word", wordText);
        updateQuery.bindValue(":phonetic", phonetic);
        updateQuery.bindValue(":id", localWordId);
        if (!updateQuery.exec()) {
            qWarning() << "Failed to update local word:" << updateQuery.lastError();
            return 0;
        }

        return localWordId;
    }

    QSqlQuery insertQuery(db);
    insertQuery.prepare(R"SQL(
        insert into words (server_word_id, word, phonetic, created_at, updated_at)
        values (:server_word_id, :word, :phonetic, CURRENT_TIMESTAMP, CURRENT_TIMESTAMP)
    )SQL");
    insertQuery.bindValue(":server_word_id", serverWordId);
    insertQuery.bindValue(":word", wordText);
    insertQuery.bindValue(":phonetic", phonetic);
    if (!insertQuery.exec()) {
        qWarning() << "Failed to insert local word:" << insertQuery.lastError();
        return 0;
    }

    return insertQuery.lastInsertId().toInt();
}

bool BooksDao::upsertBookWord(QSqlDatabase &db, int localBookId, int localWordId, const QJsonObject &word, int sortOrder) const
{
    QSqlQuery query(db);
    query.prepare("select id from book_words where book_id = :book_id and word_id = :word_id");
    query.bindValue(":book_id", localBookId);
    query.bindValue(":word_id", localWordId);
    if (!query.exec()) {
        qWarning() << "Failed to query local book-word relation:" << query.lastError();
        return false;
    }

    if (query.next()) {
        QSqlQuery updateQuery(db);
        updateQuery.prepare(R"SQL(
            update book_words
            set translate = :translate,
                sort_order = :sort_order,
                status = 1,
                updated_at = CURRENT_TIMESTAMP
            where id = :id
        )SQL");
        updateQuery.bindValue(":translate", word.value("translate").toString());
        updateQuery.bindValue(":sort_order", sortOrder);
        updateQuery.bindValue(":id", query.value("id").toInt());
        if (!updateQuery.exec()) {
            qWarning() << "Failed to update local book-word relation:" << updateQuery.lastError();
            return false;
        }

        return true;
    }

    QSqlQuery insertQuery(db);
    insertQuery.prepare(R"SQL(
        insert into book_words (book_id, word_id, translate, sort_order, status, created_at, updated_at)
        values (:book_id, :word_id, :translate, :sort_order, 1, CURRENT_TIMESTAMP, CURRENT_TIMESTAMP)
    )SQL");
    insertQuery.bindValue(":book_id", localBookId);
    insertQuery.bindValue(":word_id", localWordId);
    insertQuery.bindValue(":translate", word.value("translate").toString());
    insertQuery.bindValue(":sort_order", sortOrder);
    if (!insertQuery.exec()) {
        qWarning() << "Failed to insert local book-word relation:" << insertQuery.lastError();
        return false;
    }

    return true;
}
