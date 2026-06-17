// const.h声明客户端模块ID、请求ID和通用错误码
#ifndef CONST_H
#define CONST_H

// 模块ID
enum ModId {
    AUTH_MGR = 1, // 登录、注册、登出和token状态同步模块
    BOOK_MGR = 2, // 官方词书拉取和同步模块
    COMPETITION_MGR = 3, // 天梯赛比赛和竞赛分模块
};

// 请求类型ID
enum ReqId {
    // 用户模块
    ID_USER_REGISTER_REQ = 1001, // 注册用户请求
    ID_USER_REGISTER_RSP = 1002, // 注册用户请求回包
    ID_USER_LOGIN_REQ = 1003, // 用户登录请求
    ID_USER_LOGIN_RSP = 1004, // 用户登录请求回包
    ID_USER_ME_REQ = 1005, // 获取当前登录用户请求
    ID_USER_ME_RSP = 1006, // 获取当前登录用户请求回包
    ID_USER_AUTO_LOGIN_REQ = 1007, // 自动登录刷新请求
    ID_USER_AUTO_LOGIN_RSP = 1008, // 自动登录刷新请求回包
    ID_USER_CHANGE_PASSWORD_REQ = 1009, // 修改当前用户密码请求
    ID_USER_CHANGE_PASSWORD_RSP = 1010, // 修改当前用户密码请求回包
    ID_USER_RESET_PASSWORD_REQ = 1011, // 忘记密码重置请求
    ID_USER_RESET_PASSWORD_RSP = 1012, // 忘记密码重置请求回包
    ID_USER_REFRESH_TOKEN_REQ = 1013, // 刷新访问令牌请求
    ID_USER_REFRESH_TOKEN_RSP = 1014, // 刷新访问令牌请求回包
    // 书籍模块
    ID_BOOK_LIST_REQ = 2001, // 获取官方词书列表请求
    ID_BOOK_LIST_RSP = 2002, // 获取官方词书列表请求回包
    ID_BOOK_INFO_REQ = 2003, // 获取官方词书信息请求
    ID_BOOK_INFO_RSP = 2004, // 获取官方词书信息请求回包
    ID_BOOK_ALL_WORDS_REQ = 2005, // 获取官方词书单词请求
    ID_BOOK_ALL_WORDS_RSP = 2006, // 获取官方词书单词请求回包
    ID_BOOK_USER_BOOKS_REQ = 2007, // 获取当前用户词书同步列表请求
    ID_BOOK_USER_BOOKS_RSP = 2008, // 获取当前用户词书同步列表请求回包
    ID_BOOK_BIND_REQ = 2009, // 绑定当前用户官方词书请求
    ID_BOOK_BIND_RSP = 2010, // 绑定当前用户官方词书请求回包
    ID_BOOK_UNBIND_REQ = 2011, // 解绑当前用户官方词书请求
    ID_BOOK_UNBIND_RSP = 2012, // 解绑当前用户官方词书请求回包
    ID_BOOK_UPLOAD_CHANGES_REQ = 2013, // 上传本地词书变更请求
    ID_BOOK_UPLOAD_CHANGES_RSP = 2014, // 上传本地词书变更请求回包
    // 天梯赛模块
    ID_COMPETITION_EVENTS_REQ = 3001, // 获取天梯赛比赛列表请求
    ID_COMPETITION_EVENTS_RSP = 3002, // 获取天梯赛比赛列表请求回包
    ID_COMPETITION_WORDS_REQ = 3003, // 获取天梯赛比赛单词请求
    ID_COMPETITION_WORDS_RSP = 3004, // 获取天梯赛比赛单词请求回包
    ID_COMPETITION_SUBMIT_REQ = 3005, // 提交天梯赛比赛成绩请求
    ID_COMPETITION_SUBMIT_RSP = 3006, // 提交天梯赛比赛成绩请求回包
    ID_COMPETITION_RANKING_REQ = 3007, // 获取天梯赛排行榜请求
    ID_COMPETITION_RANKING_RSP = 3008, // 获取天梯赛排行榜请求回包
    ID_COMPETITION_RATING_REQ = 3009, // 获取天梯赛竞赛分请求
    ID_COMPETITION_RATING_RSP = 3010, // 获取天梯赛竞赛分请求回包
};

// 错误码
enum ErrorCodes {
    SUCCESS = 0, // 无错误
    SYSTEM_BAD_REQUEST = 10000, // 请求参数错误
    SYSTEM_UNAUTHORIZED = 10001, // 未授权
    SYSTEM_INTERNAL_ERROR = 10002, // 系统内部错误
    USER_EXISTS = 20101, // 用户已存在
    USER_AUTH_INCORRECT_PASSWORD = 20102, // 用户认证密码错误
    USER_NOT_EXISTS = 20103, // 用户不存在
    USER_REFRESH_TOKEN_INVALID = 20104, // 用户刷新令牌无效
};

#endif // CONST_H
