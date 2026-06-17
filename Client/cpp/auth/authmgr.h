// authmgr.h声明客户端鉴权管理模块，负责登录、注册、自动登录和密码操作
#ifndef AUTHMGR_H
#define AUTHMGR_H

#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <functional>

// AuthMgr管理客户端鉴权状态和用户登录状态同步
class AuthMgr : public QObject
{
    Q_OBJECT
public:
    explicit AuthMgr(QObject *parent = nullptr);

    /*
     * Login登录
     * @param username 用户名
     * @param password 密码
     * @param autoLogin 是否允许下次启动自动登录
     */
    Q_INVOKABLE void Login(const QString &username, const QString &password, bool autoLogin);

    /*
     * RegisterUser注册新用户
     * @param username 用户名
     * @param password 密码
     */
    Q_INVOKABLE void RegisterUser(const QString &username, const QString &password);

    /*
     * Logout退出当前登录
     */
    Q_INVOKABLE void Logout();

    /*
     * AutoLoginVerify使用本地刷新令牌进行自动登录验证
     */
    Q_INVOKABLE void AutoLoginVerify();

    /*
     * TestJwtAuth测试JWT鉴权是否成功
     */
    Q_INVOKABLE void TestJwtAuth();

    /*
     * ChangePassword修改当前登录用户密码
     * @param oldPassword 原始密码
     * @param newPassword 更新后的密码
     * @param confirmPassword 确认密码
     */
    Q_INVOKABLE void ChangePassword(const QString &oldPassword, const QString &newPassword, const QString &confirmPassword);

    /*
     * ResetPassword忘记密码重置密码
     * @param username 用户名
     * @param newPassword 新密码
     * @param confirmPassword 确认密码
     */
    Q_INVOKABLE void ResetPassword(const QString &username, const QString &newPassword, const QString &confirmPassword);

signals:
    // 发出登录成功信号
    void sig_login_success(QString username, QJsonObject icon);
    // 发出注册成功信号
    void sig_register_success();
    // 发出鉴权测试成功信号
    void sig_auth_test_success(QString username);
    // 发出自动登录成功信号
    void sig_auto_login_success(QString username, QJsonObject icon);
    // 发出退出登录成功信号
    void sig_logout_success();
    // 发出修改密码成功信号
    void sig_change_password_success();
    // 发出忘记密码重置成功信号
    void sig_reset_password_success();
    // 发送鉴权模块错误
    void sig_authmgr_error(QString message);

private slots:
    /*
     * slot_auth_mod_finish处理鉴权模块HTTP成功回包
     * @param reqId 请求ID
     * @param data 响应数据
     */
    void slot_auth_mod_finish(int reqId, QJsonObject data);

    /*
     * slot_http_failed处理HTTP失败请求
     * @param modId 请求所属模块ID
     * @param reqId 请求ID
     * @param message 错误提示
     */
    void slot_http_failed(int modId, int reqId, QString message);

private:
    using HttpHandler = std::function<void(const QJsonObject &data)>;

    /*
     * initAuthMgrHandler注册鉴权模块回包处理函数
     */
    void initAuthMgrHandler();

    /*
     * ClearAuthState清空本地登录状态
     */
    void ClearAuthState();

    QHash<int, HttpHandler> _handlers; // 网络请求的回包处理逻辑
    bool _enableAutoLogin = false; // 当前手动登录是否允许保存刷新令牌
};

#endif // AUTHMGR_H
