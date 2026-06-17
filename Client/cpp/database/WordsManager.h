#ifndef WORDSMANAGER_H
#define WORDSMANAGER_H

#include <QObject>
#include <QVariantList>
#include <QSqlQuery>
#include <QSqlError>

class WordsManager : public QObject {
    Q_OBJECT
public:
    explicit WordsManager(QObject *parent = nullptr);
    ~WordsManager();

    Q_INVOKABLE QVariantList getAllWords(int bookId);
    Q_INVOKABLE QVariantList getAllAutoShowWords(int bookId);
    Q_INVOKABLE bool deleteWordById(int wordId);
    Q_INVOKABLE bool deleteWordsById(QVariantList list);
    Q_INVOKABLE bool modifyTranslateById(int wordId, QString translage);
};

#endif // WORDSMANAGER_H
