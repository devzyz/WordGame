#include "BooksManager.h"

#include "../user/usermgr.h"

#include <QSqlDatabase>

BooksManager:: BooksManager(QObject *parent)
    :QObject(parent) {

}

BooksManager:: ~BooksManager() {

}

Q_INVOKABLE QVariantList BooksManager::getAllBooks() {
    QVariantList list;

    if (!QSqlDatabase::database().isOpen()) {
        qDebug() << "读取失败， 数据库未打开";
        return list;
    }

    QSqlQuery query(QSqlDatabase::database());
    const int userId = UserMgr::GetInstance()->GetUserId();

    query.prepare(R"SQL(
        select id, server_book_id, owner_user_id, source_type, title, category, version, description, is_system, allow_update, allow_delete
        from books
        where status = 1
          and (is_system = 1 or owner_user_id = :owner_user_id)
        order by is_system desc, id
    )SQL");
    query.bindValue(":owner_user_id", userId);

    if (!query.exec()) {
        qDebug() << "查询词书执行失败:" << query.lastError();
        return list;
    }

    while(query.next()) {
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

    // qDebug() << "C++: 查询成功，共找到" << list.size() << "本词书";

    return list;
}

/*
 * deleteBookById删除本地可删除词书
 * @param bookId 本地词书ID
 */
Q_INVOKABLE bool BooksManager::deleteBookById(int bookId) {
    if (!QSqlDatabase::database().isOpen()) {
        qDebug() << "删除失败， 数据库未打开";
        return false;
    }

    QSqlDatabase db = QSqlDatabase::database();
    _lastDeletedServerBookId = 0;
    const int userId = UserMgr::GetInstance()->GetUserId();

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
    selectBookQuery.bindValue(":owner_user_id", userId);
    if (!selectBookQuery.exec()) {
        qDebug() << "查询待删除词书失败:" << selectBookQuery.lastError();
        return false;
    }
    if (!selectBookQuery.next()) {
        qDebug() << "删除词书失败，词书不存在或不允许删除";
        return false;
    }

    const int serverBookId = selectBookQuery.value("server_book_id").toInt();
    if (!db.transaction()) {
        qDebug() << "删除词书事务开启失败:" << db.lastError();
        return false;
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
    updateBookQuery.bindValue(":owner_user_id", userId);

    if (!updateBookQuery.exec()) {
        qDebug() << "删除词书失败:" << updateBookQuery.lastError();
        db.rollback();
        return false;
    }

    if (updateBookQuery.numRowsAffected() <= 0) {
        qDebug() << "删除词书失败，词书不存在或不允许删除";
        db.rollback();
        return false;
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
        qDebug() << "删除词书单词关系失败:" << updateWordsQuery.lastError();
        db.rollback();
        return false;
    }

    if (!db.commit()) {
        qDebug() << "删除词书事务提交失败:" << db.lastError();
        return false;
    }

    _lastDeletedServerBookId = serverBookId;
    return true;
}

/*
 * takeLastDeletedServerBookId获取最近删除词书的服务端ID
 */
Q_INVOKABLE int BooksManager::takeLastDeletedServerBookId() {
    const int serverBookId = _lastDeletedServerBookId;
    _lastDeletedServerBookId = 0;
    return serverBookId;
}
