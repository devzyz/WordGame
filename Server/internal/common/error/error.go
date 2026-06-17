package apperr

// ErrorCodes 表示业务错误码
type ErrorCodes int

// AppError 表示应用层错误
type AppError struct {
	Status int
	Code   ErrorCodes
}

/*
 * NewAppError 创建应用层错误
 * @param status HTTP状态码
 * @param code 业务错误码
 */
func NewAppError(status int, code ErrorCodes) *AppError {
	return &AppError{
		Status: status,
		Code:   code,
	}
}

/*
 * Message 返回业务错误码绑定的消息
 * @param c 业务错误码
 */
func (c ErrorCodes) Message() string {
	if message, ok := codeMessages[c]; ok {
		return message
	}

	return "unknown error"
}
