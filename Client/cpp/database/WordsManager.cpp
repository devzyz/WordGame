#include "WordsManager.h"

#include "../user/usermgr.h"

namespace {
const QString kChangeDeleteWord = QStringLiteral("delete_word");
const QString kChangeUpdateTranslate = QStringLiteral("update_translate");

/*
 * insertLocalSyncChange记录本地待上传变更
 * @param db SQLite数据库连接
 * @param changeType 变更类型
 * @param localWordId 本地词书单词关系ID
 * @param translate 修改后的翻译
 */
bool insertLocalSyncChange(QSqlDatabase &db, const QString &changeType, int localWordId, const QString &translate)
{
    const int userId = UserMgr::GetInstance()->GetUserId();
    if (userId <= 0) {
        return true;
    }

    QSqlQuery selectQuery(db);
    selectQuery.prepare(R"SQL(
        select bw.book_id, b.server_book_id, bw.word_id, w.server_word_id
        from book_words bw
        inner join books b on b.id = bw.book_id
        inner join words w on w.id = bw.word_id
        where bw.id = :id
          and b.owner_user_id = :owner_user_id
          and b.server_book_id is not null
          and w.server_word_id is not null
    )SQL");
    selectQuery.bindValue(":id", localWordId);
    selectQuery.bindValue(":owner_user_id", userId);
    if (!selectQuery.exec()) {
        qDebug() << "查询本地待上传单词失败:" << selectQuery.lastError();
        return false;
    }
    if (!selectQuery.next()) {
        return true;
    }

    QSqlQuery insertQuery(db);
    insertQuery.prepare(R"SQL(
        insert into local_sync_changes (
            user_id, change_type, local_book_id, server_book_id, local_word_id, server_word_id, translate, status, created_at, updated_at
        )
        values (
            :user_id, :change_type, :local_book_id, :server_book_id, :local_word_id, :server_word_id, :translate, 0, CURRENT_TIMESTAMP, CURRENT_TIMESTAMP
        )
    )SQL");
    insertQuery.bindValue(":user_id", userId);
    insertQuery.bindValue(":change_type", changeType);
    insertQuery.bindValue(":local_book_id", selectQuery.value("book_id").toInt());
    insertQuery.bindValue(":server_book_id", selectQuery.value("server_book_id").toInt());
    insertQuery.bindValue(":local_word_id", localWordId);
    insertQuery.bindValue(":server_word_id", selectQuery.value("server_word_id").toInt());
    insertQuery.bindValue(":translate", translate);
    if (!insertQuery.exec()) {
        qDebug() << "记录本地待上传变更失败:" << insertQuery.lastError();
        return false;
    }

    return true;
}
}

WordsManager:: WordsManager(QObject *parent)
    :QObject(parent) {

}

WordsManager:: ~WordsManager() {

}

Q_INVOKABLE QVariantList WordsManager:: getAllWords(int bookId) {
    QVariantList list;

    if (!QSqlDatabase::database().isOpen()) {
        qDebug() << "读取失败， 数据库未打开";
        return list;
    }

    QSqlQuery query(QSqlDatabase::database());

    query.prepare(R"SQL(
        select bw.id, bw.book_id, b.server_book_id, w.id as word_id, w.server_word_id, w.word, bw.translate
        from book_words bw
        inner join words w on w.id = bw.word_id
        inner join books b on b.id = bw.book_id
        where bw.book_id = :book_id and bw.status = 1
        order by bw.sort_order, bw.id
    )SQL");
    query.bindValue(":book_id", bookId);

    if (!query.exec()) {
        qDebug() << "查询词书执行失败:" << query.lastError();
        return list;
    }

    while(query.next()) {
        QVariantMap wordMap;

        wordMap.insert("id", query.value("id").toInt());
        wordMap.insert("bookId", query.value("book_id").toInt());
        wordMap.insert("serverBookId", query.value("server_book_id").toInt());
        wordMap.insert("wordId", query.value("word_id").toInt());
        wordMap.insert("serverWordId", query.value("server_word_id").toInt());
        wordMap.insert("word", query.value("word").toString());
        wordMap.insert("translate", query.value("translate").toString());

        list.append(wordMap);
    }

    // qDebug() << "C++: 查询成功，共找到" << list.size() << "个单词";

    return list;
}

Q_INVOKABLE QVariantList WordsManager:: getAllAutoShowWords(int bookId) {
    QVariantList list;

    if (!QSqlDatabase::database().isOpen()) {
        qDebug() << "读取失败， 数据库未打开";
        return list;
    }

    QSqlQuery query(QSqlDatabase::database());

    query.prepare(R"SQL(
        select bw.id, bw.book_id, b.server_book_id, w.id as word_id, w.server_word_id, w.word, bw.translate
        from book_words bw
        inner join words w on w.id = bw.word_id
        inner join books b on b.id = bw.book_id
        where bw.book_id = :book_id and bw.status = 1
        order by bw.sort_order, bw.id
    )SQL");
    query.bindValue(":book_id", bookId);

    if (!query.exec()) {
        qDebug() << "查询词书执行失败:" << query.lastError();
        return list;
    }

    while(query.next()) {
        QVariantMap wordMap;

        wordMap.insert("id", query.value("id"));
        wordMap.insert("bookId", query.value("book_id"));
        wordMap.insert("serverBookId", query.value("server_book_id"));
        wordMap.insert("wordId", query.value("word_id"));
        wordMap.insert("serverWordId", query.value("server_word_id"));
        wordMap.insert("word", query.value("word"));
        wordMap.insert("translate", query.value("translate"));

        list.append(wordMap);
    }

    // qDebug() << "C++: 查询成功，共找到" << list.size() << "个单词";

    return list;
}

Q_INVOKABLE bool WordsManager:: deleteWordById(int wordId) {
    if (!QSqlDatabase::database().isOpen()) {
        qDebug() << "读取失败， 数据库未打开";
        return false;
    }

    QSqlDatabase db = QSqlDatabase::database();
    if (!db.transaction()) {
        qDebug() << "删除单词事务开启失败:" << db.lastError();
        return false;
    }

    QSqlQuery query(db);

    query.prepare("update book_words set status = 2, updated_at = CURRENT_TIMESTAMP where id = :id");
    query.bindValue(":id", wordId);

    if (!query.exec()) {
        qDebug() << "删除单词失败:" << query.lastError();
        db.rollback();
        return false;
    }

    if (query.numRowsAffected() <= 0 || !insertLocalSyncChange(db, kChangeDeleteWord, wordId, "")) {
        db.rollback();
        return false;
    }

    if (!db.commit()) {
        qDebug() << "删除单词事务提交失败:" << db.lastError();
        return false;
    }

    qDebug() << "C++: 单词删除成功";

    return true;
}

Q_INVOKABLE bool WordsManager:: deleteWordsById(QVariantList list) {
    return false;
}

Q_INVOKABLE bool WordsManager:: modifyTranslateById(int wordId, QString translate) {
    if (!QSqlDatabase::database().isOpen()) {
        qDebug() << "读取失败， 数据库未打开";
        return false;
    }

    QSqlDatabase db = QSqlDatabase::database();
    if (!db.transaction()) {
        qDebug() << "修改单词事务开启失败:" << db.lastError();
        return false;
    }

    QSqlQuery query(db);

    query.prepare("update book_words set translate = :translate, updated_at = CURRENT_TIMESTAMP where id = :id");
    query.bindValue(":id", wordId);
    query.bindValue(":translate",  translate);

    if (!query.exec()) {
        qDebug() << "修改单词失败:" << query.lastError();
        db.rollback();
        return false;
    }

    if (query.numRowsAffected() <= 0 || !insertLocalSyncChange(db, kChangeUpdateTranslate, wordId, translate)) {
        db.rollback();
        return false;
    }

    if (!db.commit()) {
        qDebug() << "修改单词事务提交失败:" << db.lastError();
        return false;
    }

    qDebug() << "C++: 单词修改成功";

    return true;
}
