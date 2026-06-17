// authmgr.cpp实现客户端鉴权管理模块，封装登录、注册、自动登录和密码接口
#include "authmgr.h"

#include "tokenstore.h"
#include "../network/httpmgr.h"
#include "../user/userdata.h"
#include "../user/usermgr.h"
#include "../utils/const.h"

#include <QJsonObject>
#include <QJsonValue>
#include <memory>

namespace {
const char *kUser_Login = "/api/v1/user/login";
const char *kUser_Register = "/api/v1/user/register";
const char *kUser_RefreshToken = "/api/v1/user/refresh_token";
const char *kUser_Me = "/api/v1/user/me";
const char *kUser_ChangePassword = "/api/v1/user/change_password";
const char *kUser_ResetPassword = "/api/v1/user/reset_password";
const QString kInvalidLoginResponseError = QStringLiteral("登录回包格式错误");
const QString kInvalidAuthTestResponseError = QStringLiteral("鉴权测试回包格式错误");
const QString kLoginRequiredError = QStringLiteral("请先登录");
const QString kLoginStateExpiredError = QStringLiteral("登录状态已过期，请重新登录");
}

/*
 * AuthMgr初始化鉴权管理器
 * @param parent 父对象
 */
AuthMgr::AuthMgr(QObject *parent)
    : QObject(parent)
{
    // 注册HTTP回包处理函数
    initAuthMgrHandler();
    // 鉴权模块成功回包统一转发到本类处理
    connect(HttpMgr::GetInstance().get(), &HttpMgr::sig_auth_mod_finish, this, &AuthMgr::slot_auth_mod_finish);
    // HTTP失败时清理自动登录临时状态
    connect(HttpMgr::GetInstance().get(), &HttpMgr::sig_http_failed, this, &AuthMgr::slot_http_failed);
}

/*
 * Login提供给QML的登录接口
 * @param username 用户名
 * @param password 密码
 * @param autoLogin 是否允许下次启动自动登录
 */
void AuthMgr::Login(const QString &username, const QString &password, bool autoLogin)
{
    _enableAutoLogin = autoLogin;

    QJsonObject data;
    data["username"] = username;
    data["password"] = password;

    HttpMgr::GetInstance()->PostHttpJsonWithoutAuth(AUTH_MGR, ID_USER_LOGIN_RSP, kUser_Login, data);
}

/*
 * RegisterUser提供给QML的注册接口
 * @param username 用户名
 * @param password 密码
 */
void AuthMgr::RegisterUser(const QString &username, const QString &password)
{
    QJsonObject data;
    data["username"] = username;
    data["password"] = password;

    HttpMgr::GetInstance()->PostHttpJsonWithoutAuth(AUTH_MGR, ID_USER_REGISTER_RSP, kUser_Register, data);
}

/*
 * Logout退出当前登录
 */
void AuthMgr::Logout()
{
    UserMgr::GetInstance()->ClearUserInfo();
    ClearAuthState();
    emit sig_logout_success();
}

/*
 * AutoLoginVerify使用本地刷新令牌进行自动登录验证
 */
void AuthMgr::AutoLoginVerify()
{
    const QString refreshToken = TokenStore::LoadPersistentRefreshToken();
    if (refreshToken.isEmpty()) {
        return;
    }

    QJsonObject data;
    data["refreshToken"] = refreshToken;
    HttpMgr::GetInstance()->PostHttpJsonWithoutAuth(AUTH_MGR, ID_USER_AUTO_LOGIN_RSP, kUser_RefreshToken, data, false);
}

/*
 * TestJwtAuth测试JWT鉴权是否成功
 */
void AuthMgr::TestJwtAuth()
{
    if (UserMgr::GetInstance()->GetUserToken().isEmpty()) {
        emit sig_authmgr_error(kLoginRequiredError);
        return;
    }

    HttpMgr::GetInstance()->GetHttpJson(AUTH_MGR, ID_USER_ME_RSP, kUser_Me);
}

/*
 * ChangePassword修改当前登录用户密码
 * @param oldPassword 原始密码
 * @param newPassword 更新后的密码
 * @param confirmPassword 确认密码
 */
void AuthMgr::ChangePassword(const QString &oldPassword, const QString &newPassword, const QString &confirmPassword)
{
    // 需要先登录，才能够改密码
    if (UserMgr::GetInstance()->GetUserToken().isEmpty()) {
        emit sig_authmgr_error(kLoginRequiredError);
        return;
    }

    QJsonObject data;
    data["oldPassword"] = oldPassword;
    data["newPassword"] = newPassword;
    data["confirmPassword"] = confirmPassword;

    HttpMgr::GetInstance()->PostHttpJson(AUTH_MGR, ID_USER_CHANGE_PASSWORD_RSP, kUser_ChangePassword, data);
}

/*
 * ResetPassword忘记密码重置密码
 * @param username 用户名
 * @param newPassword 新密码
 * @param confirmPassword 确认密码
 */
void AuthMgr::ResetPassword(const QString &username, const QString &newPassword, const QString &confirmPassword)
{
    QJsonObject data;
    data["username"] = username;
    data["newPassword"] = newPassword;
    data["confirmPassword"] = confirmPassword;

    HttpMgr::GetInstance()->PostHttpJsonWithoutAuth(AUTH_MGR, ID_USER_RESET_PASSWORD_RSP, kUser_ResetPassword, data);
}

/*
 * slot_http_failed处理HTTP失败请求
 * @param modId 请求所属模块ID
 * @param reqId 请求ID
 * @param message 错误提示
 */
void AuthMgr::slot_http_failed(int modId, int reqId, QString message)
{
    if (modId != AUTH_MGR) {
        return;
    }

    // 出现问题，则清空令牌
    if (reqId == ID_USER_AUTO_LOGIN_RSP || reqId == ID_USER_REFRESH_TOKEN_RSP) {
        UserMgr::GetInstance()->ClearUserInfo();
        ClearAuthState();
    }

    if (reqId == ID_USER_AUTO_LOGIN_RSP) {
        emit sig_authmgr_error(kLoginStateExpiredError);
        return;
    }

    Q_UNUSED(message)
}

/*
 * slot_auth_mod_finish根据请求ID处理鉴权模块回包
 * @param reqId 请求ID
 * @param data 响应数据
 */
void AuthMgr::slot_auth_mod_finish(int reqId, QJsonObject data)
{
    auto iterFind = _handlers.find(reqId);
    if (iterFind == _handlers.end()) {
        emit sig_authmgr_error(QStringLiteral("出现错误，reqId：") + QString::number(reqId) + QStringLiteral("的回包逻辑未注册"));
        return;
    }

    iterFind.value()(data);
}

/*
 * initAuthMgrHandler注册鉴权模块回包处理函数
 */
void AuthMgr::initAuthMgrHandler()
{
    // 注册成功后通知QML刷新界面
    _handlers.insert(ID_USER_REGISTER_RSP, [this](const QJsonObject &data) {
        Q_UNUSED(data)
        emit sig_register_success();
    });

    // 手动登录触发的token刷新，登录成功后保存访问令牌和刷新令牌
    _handlers.insert(ID_USER_LOGIN_RSP, [this](const QJsonObject &data) {
        const QJsonValue userValue = data.value("user");
        const QString accessToken = data.value("accessToken").toString();
        const QString refreshToken = data.value("refreshToken").toString();
        if (!userValue.isObject() || accessToken.isEmpty() || refreshToken.isEmpty()) {
            emit sig_authmgr_error(kInvalidLoginResponseError);
            return;
        }

        const QJsonObject user = userValue.toObject();
        const int uid = user.value("id").toInt();
        const QString username = user.value("username").toString();
        if (uid <= 0 || username.isEmpty()) {
            emit sig_authmgr_error(kInvalidLoginResponseError);
            return;
        }

        // 登录成功后刷新令牌始终保存到进程内，勾选自动登录时才持久化到本地
        std::shared_ptr<UserInfo> userInfo = std::make_shared<UserInfo>(uid, username, accessToken);
        UserMgr::GetInstance()->SetUserInfo(userInfo);
        TokenStore::SaveSessionRefreshToken(refreshToken);
        if (_enableAutoLogin) {
            TokenStore::SavePersistentRefreshToken(refreshToken);
        } else {
            TokenStore::ClearPersistentRefreshToken();
        }

        const QJsonObject icon = user.value("icon").isObject() ? user.value("icon").toObject() : QJsonObject();
        emit sig_login_success(username, icon);
    });

    // 鉴权测试成功后返回当前用户名
    _handlers.insert(ID_USER_ME_RSP, [this](const QJsonObject &data) {
        const int uid = data.value("id").toInt();
        const QString username = data.value("username").toString();
        if (uid <= 0 || username.isEmpty()) {
            emit sig_authmgr_error(kInvalidAuthTestResponseError);
            return;
        }

        emit sig_auth_test_success(username);
    });

    // 自动登录触发的token刷新，通过刷新令牌恢复本地用户状态
    _handlers.insert(ID_USER_AUTO_LOGIN_RSP, [this](const QJsonObject &data) {
        const QJsonValue userValue = data.value("user");
        const QString accessToken = data.value("accessToken").toString();
        const QString refreshToken = data.value("refreshToken").toString();
        if (!userValue.isObject() || accessToken.isEmpty() || refreshToken.isEmpty()) {
            emit sig_authmgr_error(kInvalidLoginResponseError);
            return;
        }

        const QJsonObject user = userValue.toObject();
        const int uid = user.value("id").toInt();
        const QString username = user.value("username").toString();
        if (uid <= 0 || username.isEmpty()) {
            emit sig_authmgr_error(kInvalidLoginResponseError);
            return;
        }

        // 自动登录成功后恢复内存登录态，并轮换本地刷新令牌
        std::shared_ptr<UserInfo> userInfo = std::make_shared<UserInfo>(uid, username, accessToken);
        UserMgr::GetInstance()->SetUserInfo(userInfo);
        TokenStore::SaveSessionRefreshToken(refreshToken);
        TokenStore::SavePersistentRefreshToken(refreshToken);

        const QJsonObject icon = user.value("icon").isObject() ? user.value("icon").toObject() : QJsonObject();
        emit sig_auto_login_success(username, icon);
    });

    // 修改密码成功后通知QML
    _handlers.insert(ID_USER_CHANGE_PASSWORD_RSP, [this](const QJsonObject &data) {
        Q_UNUSED(data)
        emit sig_change_password_success();
    });

    // 忘记密码重置成功后通知QML
    _handlers.insert(ID_USER_RESET_PASSWORD_RSP, [this](const QJsonObject &data) {
        Q_UNUSED(data)
        emit sig_reset_password_success();
    });
}

/*
 * ClearAuthState清空本地登录状态
 */
void AuthMgr::ClearAuthState()
{
    TokenStore::Clear();
}
