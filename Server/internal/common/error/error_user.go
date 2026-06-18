package apperr

// 用户模块错误码第二三位为01
const (
	CodeUserExists                ErrorCodes = 20101 // 用户已存在
	CodeUserAuthIncorrectPassword ErrorCodes = 20102 // 用户认证密码错误
	CodeUserNotExists             ErrorCodes = 20103 // 用户不存在
	CodeUserRefreshTokenInvalid   ErrorCodes = 20104 // 用户刷新令牌无效
)

var (
	ErrUserExists                = NewAppError(CodeUserExists)
	ErrUserAuthIncorrectPassword = NewAppError(CodeUserAuthIncorrectPassword)
	ErrUserNotExists             = NewAppError(CodeUserNotExists)
	ErrUserRefreshTokenInvalid   = NewAppError(CodeUserRefreshTokenInvalid)
)
