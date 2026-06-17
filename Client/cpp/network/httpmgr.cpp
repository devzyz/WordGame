// httpmgr.cpp实现客户端HTTP管理模块，统一处理JSON回包、访问令牌和令牌刷新
#include "httpmgr.h"

#include "../auth/tokenrefresher.h"
#include "../user/usermgr.h"
#include "../utils/const.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>

namespace {
constexpr int HttpSuccessStatusCode = 200;
constexpr int HttpUnauthorizedStatusCode = 401;
const QString DefaultHttpError = QStringLiteral("网络请求出错，请重试");
const QString InvalidResponseError = QStringLiteral("服务端回包格式错误");
const QString LoginExpiredError = QStringLiteral("登录已过期，请重新登录");
}

HttpMgr::HttpMgr()
    : QObject(nullptr)
{
    connect(this, &HttpMgr::sig_http_finish, this, &HttpMgr::slot_http_finish);
}

/*
 * PostHttpJson发送JSON格式HTTPPOST请求
 * @param modId 请求所属模块ID
 * @param reqId 请求ID
 * @param url 接口路径
 * @param data 请求JSON数据
 */
void HttpMgr::PostHttpJson(int modId, int reqId, const QString &url, const QJsonObject &data)
{
    HttpRequestOptions options;
    options.withAuth = true; // 携带令牌
    options.showGlobalError = true; // 显示错误提示
    options.enableTokenRefresh = true; // 失败后进行再刷新
    SendHttpJson("POST", modId, reqId, url, data, options);
}

/*
 * PostHttpJsonWithoutAuth发送不携带访问令牌的JSON格式HTTPPOST请求
 * @param modId 请求所属模块ID
 * @param reqId 请求ID
 * @param url 接口路径
 * @param data 请求JSON数据
 * @param showGlobalError 是否显示全局错误提示
 */
void HttpMgr::PostHttpJsonWithoutAuth(int modId, int reqId, const QString &url, const QJsonObject &data, bool showGlobalError)
{
    HttpRequestOptions options;
    options.withAuth = false; // 不携带令牌
    options.showGlobalError = showGlobalError; // 根据调用方决定是否显示HTTP层错误提示
    options.enableTokenRefresh = false; // 失败后不进行再刷新
    SendHttpJson("POST", modId, reqId, url, data, options);
}

/*
 * GetHttpJson发送JSON格式HTTPGET请求
 * @param modId 请求所属模块ID
 * @param reqId 请求ID
 * @param url 接口路径
 */
void HttpMgr::GetHttpJson(int modId, int reqId, const QString &url)
{
    HttpRequestOptions options;
    options.withAuth = true; // 携带令牌
    options.showGlobalError = true; // 显示错误提示
    options.enableTokenRefresh = true; // 失败后进行再刷新
    SendHttpJson("GET", modId, reqId, url, QJsonObject(), options);
}

/*
 * SendHttpJson发送JSON格式HTTP请求
 * @param method 请求方法
 * @param modId 请求所属模块ID
 * @param reqId 请求ID
 * @param url 接口路径
 * @param data 请求JSON数据
 * @param options 请求附加行为
 */
void HttpMgr::SendHttpJson(const QByteArray &method, int modId, int reqId, const QString &url, const QJsonObject &data, const HttpRequestOptions &options)
{
    // 添加上请求令牌
    const HttpCore::HeaderMap headers = options.withAuth ? HttpCore::BearerHeaders(UserMgr::GetInstance()->GetUserToken()) : HttpCore::HeaderMap();
    const auto callback = [this, method, modId, reqId, url, data, options](const HttpRawResult &result) {
        HandleHttpFinished(result, method, modId, reqId, url, data, options);
    };
    if (method == "GET") {
        _httpCore.Get(url, headers, callback);
        return;
    } else {
        _httpCore.PostJson(url, data, headers, callback);
        return;
    }
}

/*
 * HandleHttpFinished处理HTTP基础回包
 * @param result HTTP基础请求结果
 * @param method 请求方法
 * @param modId 请求所属模块ID
 * @param reqId 请求ID
 * @param url 接口路径
 * @param data 请求JSON数据
 * @param options 请求附加行为
 */
void HttpMgr::HandleHttpFinished(const HttpRawResult &result, const QByteArray &method, int modId,
                                 int reqId, const QString &url, const QJsonObject &data, const HttpRequestOptions &options)
{
    // 网络错误
    if (!result.networkOk && result.httpStatusCode == 0) {
        EmitHttpError(modId, reqId, DefaultHttpError, options.showGlobalError);
        return;
    }

    // 网络错误码不为200
    if (result.httpStatusCode != HttpSuccessStatusCode) {
        EmitHttpError(modId, reqId, DefaultHttpError, options.showGlobalError);
        return;
    }

    // 取到json结构
    QJsonObject response;
    if (!ParseJsonObject(result.body, response)) {
        EmitHttpError(modId, reqId, DefaultHttpError, options.showGlobalError);
        return;
    }

    // 取出所有的json字段
    const QJsonValue codeValue = response.value("code");
    const QJsonValue messageValue = response.value("message");
    const QJsonValue dataValue = response.value("data");
    if (!codeValue.isDouble() || !messageValue.isString() || dataValue.isUndefined()) {
        EmitHttpError(modId, reqId, InvalidResponseError, options.showGlobalError);
        return;
    }

    // 短效令牌失效属于业务失败，HTTP状态码仍然为200，此处根据业务码触发刷新
    const int code = codeValue.toInt();
    const QString message = messageValue.toString();
    if (code == ErrorCodes::SYSTEM_UNAUTHORIZED && options.enableTokenRefresh && options.withAuth) {
        RefreshAccessTokenAndRetry(method, modId, reqId, url, data, options);
        return;
    }

    // 判断业务码是否为0
    if (code != ErrorCodes::SUCCESS) {
        const QString errorMessage = ResolveBusinessErrorMessage(code, message);
        EmitHttpError(modId, reqId, errorMessage, options.showGlobalError);
        return;
    }

    if (!dataValue.isObject()) {
        EmitHttpError(modId, reqId, InvalidResponseError, options.showGlobalError);
        return;
    }

    // 发出http请求结束信号
    const QJsonObject jsonData = dataValue.toObject();
    emit sig_http_finish(modId, reqId, jsonData);
}

/*
 * RefreshAccessTokenAndRetry刷新访问令牌并重试原请求
 * @param method 请求方法
 * @param modId 请求所属模块ID
 * @param reqId 请求ID
 * @param url 接口路径
 * @param data 请求JSON数据
 * @param options 请求附加行为
 */
void HttpMgr::RefreshAccessTokenAndRetry(const QByteArray &method, int modId, int reqId, const QString &url, const QJsonObject &data, const HttpRequestOptions &options)
{
    // 调用RefreshAccessToken，将后面的回调函数投递到队列中
    // 当自动刷新短效令牌结束之后，如果短效令牌更新成功，则会依次，调用对应的回调函数，将请求再发送一次
    TokenRefresher::GetInstance()->RefreshAccessToken([this, method, modId, reqId, url, data, options](bool success, QJsonObject user) {
        Q_UNUSED(user)
        if (!success) {
            EmitHttpError(modId, reqId, LoginExpiredError, options.showGlobalError);
            return;
        }

        // 刷新成功后只重试一次，避免服务端持续401时无限循环
        HttpRequestOptions retryOptions = options;
        retryOptions.enableTokenRefresh = false;
        SendHttpJson(method, modId, reqId, url, data, retryOptions);
    });
}

/*
 * ParseJsonObject解析JSON对象响应体
 * @param body 原始响应体
 * @param json 解析后的JSON对象
 */
bool HttpMgr::ParseJsonObject(const QByteArray &body, QJsonObject &json) const
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(body, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        return false;
    }

    json = document.object();
    return true;
}

/*
 * ResolveBusinessErrorMessage转换服务端业务错误提示
 * @param code 服务端业务错误码
 * @param message 服务端业务错误信息
 */
QString HttpMgr::ResolveBusinessErrorMessage(int code, const QString &message) const
{
    switch (code) {
    case ErrorCodes::SYSTEM_BAD_REQUEST:
        return QStringLiteral("请求参数错误");
    case ErrorCodes::SYSTEM_UNAUTHORIZED:
        return LoginExpiredError;
    case ErrorCodes::SYSTEM_INTERNAL_ERROR:
        return QStringLiteral("服务端内部错误");
    case ErrorCodes::USER_EXISTS:
        return QStringLiteral("该账号已注册");
    case ErrorCodes::USER_AUTH_INCORRECT_PASSWORD:
        return QStringLiteral("账号或密码错误");
    case ErrorCodes::USER_NOT_EXISTS:
        return QStringLiteral("该账号未注册，请先注册");
    case ErrorCodes::USER_REFRESH_TOKEN_INVALID:
        return LoginExpiredError;
    default:
        break;
    }

    return message.isEmpty() ? DefaultHttpError : message;
}

/*
 * slot_http_finish根据模块转发HTTP成功回包
 * @param modId 请求所属模块ID
 * @param reqId 请求ID
 * @param data 响应数据
 */
void HttpMgr::slot_http_finish(int modId, int reqId, QJsonObject data)
{
    switch (modId) {
    case AUTH_MGR:
        emit sig_auth_mod_finish(reqId, data);
        break;
    case BOOK_MGR:
        emit sig_book_mod_finish(reqId, data);
        break;
    case COMPETITION_MGR:
        emit sig_competition_mod_finish(reqId, data);
        break;
    default:
        break;
    }
}

/*
 * EmitHttpError发送HTTP失败信号
 * @param modId 请求所属模块ID
 * @param reqId 请求ID
 * @param message 错误提示
 * @param showGlobalError 是否显示全局错误提示
 */
void HttpMgr::EmitHttpError(int modId, int reqId, const QString &message, bool showGlobalError)
{
    // 发出失败信号，清理缓存
    emit sig_http_failed(modId, reqId, message);
    if (showGlobalError) {
        // 发出全局错误提示信息
        emit sig_http_error(message);
    }
}
