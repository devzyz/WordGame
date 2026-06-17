#ifndef BOOKSMANAGER_H
#define BOOKSMANAGER_H

#include <QObject>
#include <QVariantList>
#include <QSqlQuery>
#include <QSqlError>

class BooksManager: public QObject {
    Q_OBJECT
public:
    explicit BooksManager(QObject *parent = nullptr);
    ~BooksManager();

    Q_INVOKABLE QVariantList getAllBooks();
    /*
     * deleteBookById删除本地可删除词书
     * @param bookId 本地词书ID
     */
    Q_INVOKABLE bool deleteBookById(int bookId);
    /*
     * takeLastDeletedServerBookId获取最近删除词书的服务端ID
     */
    Q_INVOKABLE int takeLastDeletedServerBookId();

private:
    int _lastDeletedServerBookId = 0; // 最近一次本地删除词书对应的服务端词书ID
};

#endif // BOOKSMANAGER_H
