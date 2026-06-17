// httpmgr.h声明客户端HTTP管理模块，统一发送JSON请求并转发服务端统一回包
#ifndef HTTPMGR_H
#define HTTPMGR_H

#include <QJsonObject>
#include <QObject>

#include "httpcore.h"
#include "../utils/singleton.h"

// HttpRequestOptions表示一次普通JSON请求的附加行为
struct HttpRequestOptions {
    bool withAuth = true; // 是否携带访问令牌
    bool showGlobalError = true; // 是否显示全局错误提示
    bool enableTokenRefresh = true; // 是否允许401后刷新令牌并重试
};

// HttpMgr统一封装HTTP请求、JWT请求头和模块回包分发
class HttpMgr : public QObject, public Singleton<HttpMgr>, public std::enable_shared_from_this<HttpMgr>
{
    Q_OBJECT
    friend class Singleton<HttpMgr>;

public:
    ~HttpMgr() override = default;

    /*
     * PostHttpJson发送JSON格式HTTPPOST请求
     * @param modId 请求所属模块ID
     * @param reqId 请求ID
     * @param url 接口路径
     * @param data 请求JSON数据
     */
    void PostHttpJson(int modId, int reqId, const QString &url, const QJsonObject &data);

    /*
     * PostHttpJsonWithoutAuth发送不携带访问令牌的JSON格式HTTPPOST请求
     * @param modId 请求所属模块ID
     * @param reqId 请求ID
     * @param url 接口路径
     * @param data 请求JSON数据
     * @param showGlobalError 是否显示全局错误提示
     */
    void PostHttpJsonWithoutAuth(int modId, int reqId, const QString &url, const QJsonObject &data, bool showGlobalError = true);

    /*
     * GetHttpJson发送JSON格式HTTPGET请求
     * @param modId 请求所属模块ID
     * @param reqId 请求ID
     * @param url 接口路径
     */
    void GetHttpJson(int modId, int reqId, const QString &url);

signals:
    // HTTP回包确认无错误后发出，slot_http_finish会根据modId转发到对应Manager
    void sig_http_finish(int modId, int reqId, QJsonObject data);
    // HTTP层统一错误提示，QML监听后弹Toast
    void sig_http_error(QString message);
    // HTTP请求失败，业务模块可按请求ID处理清理逻辑
    void sig_http_failed(int modId, int reqId, QString message);
    // 鉴权模块完成，发送信号给AuthMgr处理具体业务
    void sig_auth_mod_finish(int reqId, QJsonObject data);
    // 词书模块完成，发送信号给BookMgr处理具体业务
    void sig_book_mod_finish(int reqId, QJsonObject data);
    // 天梯赛模块完成，发送信号给CompetitionMgr处理具体业务
    void sig_competition_mod_finish(int reqId, QJsonObject data);

private slots:
    /*
     * slot_http_finish根据模块转发HTTP成功回包
     * @param modId 请求所属模块ID
     * @param reqId 请求ID
     * @param data 响应数据
     */
    void slot_http_finish(int modId, int reqId, QJsonObject data);

private:
    HttpMgr();

    /*
     * SendHttpJson发送JSON格式HTTP请求
     * @param method 请求方法
     * @param modId 请求所属模块ID
     * @param reqId 请求ID
     * @param url 接口路径
     * @param data 请求JSON数据
     * @param options 请求附加行为
     */
    void SendHttpJson(const QByteArray &method, int modId, int reqId, const QString &url, const QJsonObject &data, const HttpRequestOptions &options);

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
    void HandleHttpFinished(const HttpRawResult &result, const QByteArray &method, int modId, int reqId, const QString &url, const QJsonObject &data, const HttpRequestOptions &options);

    /*
     * RefreshAccessTokenAndRetry刷新访问令牌并重试原请求
     * @param method 请求方法
     * @param modId 请求所属模块ID
     * @param reqId 请求ID
     * @param url 接口路径
     * @param data 请求JSON数据
     * @param options 请求附加行为
     */
    void RefreshAccessTokenAndRetry(const QByteArray &method, int modId, int reqId, const QString &url, const QJsonObject &data, const HttpRequestOptions &options);

    /*
     * ParseJsonObject解析JSON对象响应体
     * @param body 原始响应体
     * @param json 解析后的JSON对象
     */
    bool ParseJsonObject(const QByteArray &body, QJsonObject &json) const;

    /*
     * ResolveBusinessErrorMessage转换服务端业务错误提示
     * @param code 服务端业务错误码
     * @param message 服务端业务错误信息
     */
    QString ResolveBusinessErrorMessage(int code, const QString &message) const;

    /*
     * EmitHttpError发送HTTP失败信号
     * @param modId 请求所属模块ID
     * @param reqId 请求ID
     * @param message 错误提示
     * @param showGlobalError 是否显示全局错误提示
     */
    void EmitHttpError(int modId, int reqId, const QString &message, bool showGlobalError);

    HttpCore _httpCore; // HTTP基础请求器
};

#endif // HTTPMGR_H
