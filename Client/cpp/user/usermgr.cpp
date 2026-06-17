#include "usermgr.h"

UserMgr::UserMgr()
{

}

void UserMgr::SetUserInfo(std::shared_ptr<UserInfo> userInfo)
{
    _user_info = userInfo;
}

std::shared_ptr<UserInfo> UserMgr::GetUserInfo()
{
    return _user_info;
}

QString UserMgr::GetUserToken()
{
    if (!_user_info) {
        return "";
    }

    return _user_info->_token;
}

int UserMgr::GetUserId() {
    if (!_user_info) {
        return 0;
    }

    return _user_info->_uid;
}

QString UserMgr::GetUsername()
{
    if (!_user_info) {
        return "";
    }

    return _user_info->_username;
}

/*
 * ClearUserInfo清空当前客户端用户信息
 */
void UserMgr::ClearUserInfo()
{
    _user_info.reset();
}
