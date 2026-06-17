// httpcore.cpp实现客户端HTTP基础能力，供业务HTTP、Token刷新和资源模块复用
#include "httpcore.h"

#include "../utils/configmgr.h"

#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QUrl>
#include <QVariant>

namespace {
constexpr int kRequestTimeoutMs = 15000;
const QString kNetworkError = QStringLiteral("网络请求出错，请重试");
}

/*
 * HttpCore初始化HTTP基础请求器
 * @param parent 父对象
 */
HttpCore::HttpCore(QObject *parent)
    : QObject(parent)
{
}

/*
 * Get发送HTTPGET请求
 * @param url 接口路径或完整URL
 * @param headers 请求头
 * @param callback 请求完成回调
 */
void HttpCore::Get(const QString &url, const HeaderMap &headers, ResultCallback callback)
{
    QNetworkReply *reply = _networkManager.get(CreateRequest(url, headers));
    BindTimeout(reply);
    connect(reply, &QNetworkReply::finished, this, [this, reply, callback]() {
        HandleReply(reply, callback);
    });
}

/*
 * PostJson发送JSON格式HTTPPOST请求
 * @param url 接口路径或完整URL
 * @param data 请求JSON数据
 * @param headers 请求头
 * @param callback 请求完成回调
 */
void HttpCore::PostJson(const QString &url, const QJsonObject &data, const HeaderMap &headers, ResultCallback callback)
{
    HeaderMap requestHeaders = headers;
    requestHeaders.insert("Content-Type", "application/json");
    const QByteArray body = QJsonDocument(data).toJson(QJsonDocument::Compact);
    QNetworkReply *reply = _networkManager.post(CreateRequest(url, requestHeaders), body);
    BindTimeout(reply);
    connect(reply, &QNetworkReply::finished, this, [this, reply, callback]() {
        HandleReply(reply, callback);
    });
}

/*
 * PostMultipart发送multipart格式HTTPPOST请求
 * @param url 接口路径或完整URL
 * @param multiPart multipart请求体
 * @param headers 请求头
 * @param callback 请求完成回调
 */
void HttpCore::PostMultipart(const QString &url, QHttpMultiPart *multiPart, const HeaderMap &headers, ResultCallback callback)
{
    QNetworkReply *reply = _networkManager.post(CreateRequest(url, headers), multiPart);
    multiPart->setParent(reply);
    BindTimeout(reply);
    connect(reply, &QNetworkReply::finished, this, [this, reply, callback]() {
        HandleReply(reply, callback);
    });
}

/*
 * BearerHeaders构造访问令牌请求头
 * @param token 访问令牌
 */
HttpCore::HeaderMap HttpCore::BearerHeaders(const QString &token)
{
    HeaderMap headers;
    if (!token.isEmpty()) {
        headers.insert("Authorization", ("Bearer " + token).toUtf8());
    }

    return headers;
}

/*
 * BuildHttpUrl构造完整HTTPURL
 * @param url 接口路径或完整URL
 */
QString HttpCore::BuildHttpUrl(const QString &url) const
{
    if (url.startsWith("http://") || url.startsWith("https://")) {
        return url;
    }

    QString suffix = url;
    if (!suffix.startsWith('/')) {
        suffix.prepend('/');
    }

    return ConfigMgr::GetInstance()->GetServerPath() + suffix;
}

/*
 * CreateRequest创建网络请求对象
 * @param url 接口路径或完整URL
 * @param headers 请求头
 */
QNetworkRequest HttpCore::CreateRequest(const QString &url, const HeaderMap &headers) const
{
    QNetworkRequest request{QUrl(BuildHttpUrl(url))};
    for (auto iter = headers.constBegin(); iter != headers.constEnd(); ++iter) {
        request.setRawHeader(iter.key(), iter.value());
    }

    return request;
}

/*
 * HandleReply处理网络回包
 * @param reply 网络回包
 * @param callback 请求完成回调
 */
void HttpCore::HandleReply(QNetworkReply *reply, ResultCallback callback)
{
    HttpRawResult result;
    // 设置状态码
    const QVariant statusAttribute = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
    result.httpStatusCode = statusAttribute.isValid() ? statusAttribute.toInt() : 0;
    result.networkOk = reply->error() == QNetworkReply::NoError || result.httpStatusCode > 0;
    result.body = reply->readAll();

    if (!result.networkOk) {
        result.errorMessage = kNetworkError;
    }

    reply->deleteLater();
    if (callback) {
        callback(result);
    }
}

/*
 * BindTimeout绑定请求超时控制
 * @param reply 网络回包
 */
void HttpCore::BindTimeout(QNetworkReply *reply) const
{
    QTimer::singleShot(kRequestTimeoutMs, reply, [reply]() {
        if (reply->isRunning()) {
            reply->abort();
        }
    });
}
