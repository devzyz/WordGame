#include "BooksManager.h"

#include "BooksDao.h"
#include "../user/usermgr.h"

BooksManager:: BooksManager(QObject *parent)
    :QObject(parent) {

}

BooksManager:: ~BooksManager() {

}

Q_INVOKABLE QVariantList BooksManager::getAllBooks() {
    return BooksDao().getAllBooks(UserMgr::GetInstance()->GetUserId());
}

/*
 * deleteBookById删除本地可删除词书
 * @param bookId 本地词书ID
 */
Q_INVOKABLE bool BooksManager::deleteBookById(int bookId) {
    _lastDeletedServerBookId = 0;
    const BooksDao::DeleteBookResult result = BooksDao().deleteBookById(bookId, UserMgr::GetInstance()->GetUserId());
    if (!result.success) {
        return false;
    }

    _lastDeletedServerBookId = result.serverBookId;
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
