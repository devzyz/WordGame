#ifndef BOOKSDAO_H
#define BOOKSDAO_H

#include <QJsonArray>
#include <QJsonObject>
#include <QVariantList>
#include <QVariantMap>

class QSqlDatabase;

class BooksDao
{
public:
    struct DeleteBookResult {
        bool success = false;
        int serverBookId = 0;
    };

    QVariantList getAllBooks(int ownerUserId) const;
    DeleteBookResult deleteBookById(int bookId, int ownerUserId) const;

    QVariantMap queryLocalOfficialBook(int serverBookId, int ownerUserId) const;
    int upsertBookShell(const QJsonObject &book, int ownerUserId) const;
    bool saveWordsPage(int localBookId, const QJsonArray &words, int offset) const;
    bool finishSyncBook(int localBookId, int version, int total) const;
    bool updateLocalBookSyncState(int userId) const;
    bool hasCurrentUserLocalBooks(int userId) const;

private:
    int ensureLocalWord(QSqlDatabase &db, const QJsonObject &word) const;
    bool upsertBookWord(QSqlDatabase &db, int localBookId, int localWordId, const QJsonObject &word, int sortOrder) const;
};

#endif // BOOKSDAO_H
