#include "WordsManager.h"

#include "WordsDao.h"
#include "../user/usermgr.h"

WordsManager:: WordsManager(QObject *parent)
    :QObject(parent) {

}

WordsManager:: ~WordsManager() {

}

Q_INVOKABLE QVariantList WordsManager:: getAllWords(int bookId) {
    return WordsDao().getAllWords(bookId);
}

Q_INVOKABLE QVariantList WordsManager:: getAllAutoShowWords(int bookId) {
    return WordsDao().getAllAutoShowWords(bookId);
}

Q_INVOKABLE bool WordsManager:: deleteWordById(int wordId) {
    return WordsDao().deleteWordById(wordId, UserMgr::GetInstance()->GetUserId());
}

Q_INVOKABLE bool WordsManager:: deleteWordsById(QVariantList list) {
    Q_UNUSED(list)
    return false;
}

Q_INVOKABLE bool WordsManager:: modifyTranslateById(int wordId, QString translate) {
    return WordsDao().modifyTranslateById(wordId, translate, UserMgr::GetInstance()->GetUserId());
}
