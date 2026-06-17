// tokenrefresher.h声明客户端访问令牌刷新器，统一处理RefreshToken轮换和并发刷新
#ifndef TOKENREFRESHER_H
#define TOKENREFRESHER_H

#include "../network/httpcore.h"
#include "../utils/singleton.h"

#include <QJsonObject>
#include <QObject>
#include <functional>

// TokenRefresher统一封装访问令牌刷新逻辑，避免多个网络模块重复使用刷新令牌
class TokenRefresher : public QObject, public Singleton<TokenRefresher>
{
    Q_OBJECT
    friend class Singleton<TokenRefresher>;

public:
    using RefreshCallback = std::function<void(bool success, QJsonObject user)>;

    ~TokenRefresher() override = default;

    /*
     * RefreshAccessToken使用本地刷新令牌换取新的双Token
     * @param callback 刷新完成后的回调
     */
    void RefreshAccessToken(RefreshCallback callback);

private:
    TokenRefresher();

    /*
     * StartRefresh发起实际刷新请求
     */
    void StartRefresh();

    /*
     * FinishRefresh通知所有等待刷新结果的请求
     * @param success 是否刷新成功
     * @param user 服务端返回的用户信息
     */
    void FinishRefresh(bool success, const QJsonObject &user);

    HttpCore _httpCore; // 刷新令牌专用HTTP基础请求器
    QVector<RefreshCallback> _callbacks; // 等待当前刷新结果的回调队列
    bool _refreshing = false; // 是否已有刷新请求正在执行
};

#endif // TOKENREFRESHER_H
