// tokenstore.h声明客户端令牌存储封装，后续可以替换为QtKeychain实现
#ifndef TOKENSTORE_H
#define TOKENSTORE_H

#include <QString>

class TokenStore
{
public:
    /*
     * SaveSessionRefreshToken保存当前进程内刷新令牌
     * @param refreshToken 刷新令牌
     */
    static void SaveSessionRefreshToken(const QString &refreshToken);

    /*
     * LoadSessionRefreshToken读取当前进程内刷新令牌
     */
    static QString LoadSessionRefreshToken();

    /*
     * SavePersistentRefreshToken保存本地持久化刷新令牌
     * @param refreshToken 刷新令牌
     */
    static void SavePersistentRefreshToken(const QString &refreshToken);

    /*
     * LoadPersistentRefreshToken读取本地持久化刷新令牌
     */
    static QString LoadPersistentRefreshToken();

    /*
     * ClearPersistentRefreshToken清空本地持久化刷新令牌
     */
    static void ClearPersistentRefreshToken();

    /*
     * Clear清空所有刷新令牌
     */
    static void Clear();

private:
    static QString _sessionRefreshToken; // 当前进程内刷新令牌
};

#endif // TOKENSTORE_H
