// httpcore.h声明客户端HTTP基础能力，只负责请求发送、状态码、原始响应体和回包释放
#ifndef HTTPCORE_H
#define HTTPCORE_H

#include <QByteArray>
#include <QHttpMultiPart>
#include <QJsonObject>
#include <QMap>
#include <QNetworkAccessManager>
#include <QObject>
#include <QString>
#include <functional>

// HttpRawResult表示一次HTTP请求的原始结果
struct HttpRawResult {
    int httpStatusCode = 0; // HTTP状态码
    bool networkOk = false; // 网络层是否成功拿到HTTP回包
    QString errorMessage; // 网络层错误信息
    QByteArray body; // 原始响应体
};

// HttpCore封装最底层HTTP能力，不处理JSON解析、业务code、Toast、Token刷新和模块分发
class HttpCore : public QObject
{
    Q_OBJECT
public:
    using HeaderMap = QMap<QByteArray, QByteArray>;
    using ResultCallback = std::function<void(const HttpRawResult &result)>;

    explicit HttpCore(QObject *parent = nullptr);

    /*
     * Get发送HTTPGET请求
     * @param url 接口路径或完整URL
     * @param headers 请求头
     * @param callback 请求完成回调
     */
    void Get(const QString &url, const HeaderMap &headers, ResultCallback callback);

    /*
     * PostJson发送JSON格式HTTPPOST请求
     * @param url 接口路径或完整URL
     * @param data 请求JSON数据
     * @param headers 请求头
     * @param callback 请求完成回调
     */
    void PostJson(const QString &url, const QJsonObject &data, const HeaderMap &headers, ResultCallback callback);

    /*
     * PostMultipart发送multipart格式HTTPPOST请求
     * @param url 接口路径或完整URL
     * @param multiPart multipart请求体
     * @param headers 请求头
     * @param callback 请求完成回调
     */
    void PostMultipart(const QString &url, QHttpMultiPart *multiPart, const HeaderMap &headers, ResultCallback callback);

    /*
     * BearerHeaders构造访问令牌请求头
     * @param token 访问令牌
     */
    static HeaderMap BearerHeaders(const QString &token);

    /*
     * BuildHttpUrl构造完整HTTPURL
     * @param url 接口路径或完整URL
     */
    QString BuildHttpUrl(const QString &url) const;

private:
    /*
     * CreateRequest创建网络请求对象
     * @param url 接口路径或完整URL
     * @param headers 请求头
     */
    QNetworkRequest CreateRequest(const QString &url, const HeaderMap &headers) const;

    /*
     * HandleReply处理网络回包
     * @param reply 网络回包
     * @param callback 请求完成回调
     */
    void HandleReply(QNetworkReply *reply, ResultCallback callback);

    /*
     * BindTimeout绑定请求超时控制
     * @param reply 网络回包
     */
    void BindTimeout(QNetworkReply *reply) const;

    QNetworkAccessManager _networkManager; // 底层HTTP请求管理器
};

#endif // HTTPCORE_H
