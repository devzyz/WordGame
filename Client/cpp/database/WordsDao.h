#ifndef WORDSDAO_H
#define WORDSDAO_H

#include <QVariantList>

class QSqlDatabase;
class QString;

class WordsDao
{
public:
    QVariantList getAllWords(int bookId) const;
    QVariantList getAllAutoShowWords(int bookId) const;
    bool deleteWordById(int wordId, int userId) const;
    bool modifyTranslateById(int wordId, const QString &translate, int userId) const;

private:
    bool insertLocalSyncChange(QSqlDatabase &db, const QString &changeType, int userId, int localWordId, const QString &translate) const;
};

#endif // WORDSDAO_H
