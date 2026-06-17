package apperr

var codeMessages = map[ErrorCodes]string{
	// 成功响应
	CodeSuccess: "ok", // 成功

	// 系统模块错误
	CodeSystemBadRequest:    "bad request",    // 请求参数错误
	CodeSystemUnauthorized:  "unauthorized",   // 未授权
	CodeSystemInternalError: "internal error", // 系统内部错误

	// 用户模块错误
	CodeUserExists:                "user already exists",   // 用户已存在
	CodeUserAuthIncorrectPassword: "incorrect password",    // 用户认证密码错误
	CodeUserNotExists:             "user not exists",       // 用户不存在
	CodeUserRefreshTokenInvalid:   "refresh token invalid", // 用户刷新令牌无效

	// 单词书模块错误
	CodeBookNotFound: "word book not found", // 单词书不存在

	// 资源模块错误
	CodeResourceInvalidType: "resource type invalid",  // 资源类型不支持
	CodeResourceUploadFail:  "resource upload failed", // 资源上传失败
	CodeResourceNotFound:    "resource not found",     // 资源不存在

	// 天梯赛模块错误
	CodeCompetitionEventNotFound: "competition event not found", // 比赛不存在
	CodeCompetitionRecordInvalid: "competition record invalid",  // 比赛记录无效
}
