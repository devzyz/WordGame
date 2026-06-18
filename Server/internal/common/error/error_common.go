package apperr

const (
	CodeSuccess             ErrorCodes = 0     // 成功
	CodeSystemBadRequest    ErrorCodes = 10000 // 请求参数错误
	CodeSystemUnauthorized  ErrorCodes = 10001 // 未授权
	CodeSystemInternalError ErrorCodes = 10002 // 系统内部错误
)

var (
	ErrSystemBadRequest    = NewAppError(CodeSystemBadRequest)
	ErrSystemUnauthorized  = NewAppError(CodeSystemUnauthorized)
	ErrSystemInternalError = NewAppError(CodeSystemInternalError)
)
