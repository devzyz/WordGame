#ifndef USERMGR_H
#define USERMGR_H

#include "./cpp/utils/singleton.h"
#include "userdata.h"

#include <memory>
#include <string>

// 当前客户端的用户管理单例类
class UserMgr : public Singleton<UserMgr>
{
    friend class Singleton<UserMgr>;

public:
    ~UserMgr() = default;

    // 设置当前客户端的用户信息
    void SetUserInfo(std::shared_ptr<UserInfo> userInfo);
    // 获取当前客户端的用户信息
    std::shared_ptr<UserInfo> GetUserInfo();
    // 获取token
    QString GetUserToken();
    // 获取uid
    int GetUserId();
    // 获取用户名
    QString GetUsername();
    /*
     * ClearUserInfo清空当前客户端用户信息
     */
    void ClearUserInfo();

private:
    UserMgr();

    // 保存当前客户端的用户信息
    std::shared_ptr<UserInfo> _user_info;
};

#endif // USERMGR_H
