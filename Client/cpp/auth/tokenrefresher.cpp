// tokenrefresher.cpp实现客户端访问令牌刷新器，负责请求刷新接口并更新本地登录态
#include "tokenrefresher.h"

#include "tokenstore.h"
#include "../user/userdata.h"
#include "../user/usermgr.h"
#include "../utils/const.h"

#include <QJsonDocument>
#include <QJsonParseError>
#include <memory>

namespace {
constexpr int HttpSuccessStatusCode = 200;
const char *kUser_RefreshToken = "/api/v1/user/refresh_token";
}

/*
 * TokenRefresher初始化访问令牌刷新器
 */
TokenRefresher::TokenRefresher()
    : QObject(nullptr)
{
}

/*
 * RefreshAccessToken使用本地刷新令牌换取新的双Token
 * @param callback 刷新完成后的回调
 *
 * 这里保存一个回调队列
 */
void TokenRefresher::RefreshAccessToken(RefreshCallback callback)
{
    // 将当前所有因为401失效的请求，进行保存，等待令牌刷新后重试
    _callbacks.push_back(std::move(callback));
    // 保证只会发送一次
    if (_refreshing) {
        return;
    }

    _refreshing = true;
    StartRefresh();
}

/*
 * StartRefresh发起实际刷新请求
 */
void TokenRefresher::StartRefresh()
{
    // 静默刷新只依赖当前进程内刷新令牌，不要求用户勾选自动登录
    const QString refreshToken = TokenStore::LoadSessionRefreshToken();
    if (refreshToken.isEmpty()) {
        UserMgr::GetInstance()->ClearUserInfo();
        TokenStore::ClearPersistentRefreshToken();
        FinishRefresh(false, QJsonObject());
        return;
    }

    // 添加令牌
    QJsonObject refreshBody;
    refreshBody["refreshToken"] = refreshToken;

    _httpCore.PostJson(kUser_RefreshToken, refreshBody, HttpCore::HeaderMap(), [this](const HttpRawResult &result) {
        if (!result.networkOk || result.httpStatusCode != HttpSuccessStatusCode) {
            // 刷新令牌失败时清理本地登录态，避免后续继续携带无效凭据
            UserMgr::GetInstance()->ClearUserInfo();
            TokenStore::Clear();
            FinishRefresh(false, QJsonObject());
            return;
        }

        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(result.body, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            UserMgr::GetInstance()->ClearUserInfo();
            TokenStore::Clear();
            FinishRefresh(false, QJsonObject());
            return;
        }

        const QJsonObject response = document.object();
        const QJsonObject responseData = response.value("data").toObject();
        const QJsonObject user = responseData.value("user").toObject();
        const QString accessToken = responseData.value("accessToken").toString();
        const QString newRefreshToken = responseData.value("refreshToken").toString();
        const int uid = user.value("id").toInt();
        const QString username = user.value("username").toString();
        if (response.value("code").toInt() != ErrorCodes::SUCCESS || accessToken.isEmpty() || newRefreshToken.isEmpty() || uid <= 0 || username.isEmpty()) {
            // 服务端统一回包不符合双Token登录态要求时同样视为刷新失败
            UserMgr::GetInstance()->ClearUserInfo();
            TokenStore::Clear();
            FinishRefresh(false, QJsonObject());
            return;
        }

        // 刷新成功后更新访问令牌和进程内刷新令牌，只有已开启自动登录时才轮换本地令牌
        std::shared_ptr<UserInfo> userInfo = std::make_shared<UserInfo>(uid, username, accessToken);
        UserMgr::GetInstance()->SetUserInfo(userInfo);
        // 是否有本地令牌
        const bool hasPersistentRefreshToken = !TokenStore::LoadPersistentRefreshToken().isEmpty();
        TokenStore::SaveSessionRefreshToken(newRefreshToken);
        // 如果有本地令牌，则进行更新本地令牌
        if (hasPersistentRefreshToken) {
            TokenStore::SavePersistentRefreshToken(newRefreshToken);
        }

        FinishRefresh(true, user);
    });
}

/*
 * FinishRefresh通知所有等待刷新结果的请求
 * @param success 是否刷新成功
 * @param user 服务端返回的用户信息
 */
void TokenRefresher::FinishRefresh(bool success, const QJsonObject &user)
{
    QVector<RefreshCallback> callbacks;
    // 拿到等待回调的队列，这里通过交换两者来实现
    // 这里的逻辑是，如果出现401错误，则调用这里刷新令牌，如果成功，则在所有的回调函数中，会再次发送上次未成功的请求
    // 如果刷新失败，则不在发送请求
    callbacks.swap(_callbacks);
    _refreshing = false;

    for (const auto &callback : callbacks) {
        if (callback) {
            callback(success, user);
        }
    }
}
