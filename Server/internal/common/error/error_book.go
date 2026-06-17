package apperr

import "net/http"

// 单词书模块错误码第二三位为02
const (
	CodeBookNotFound ErrorCodes = 20201 // 单词书不存在
)

var (
	ErrBookNotFound = NewAppError(http.StatusNotFound, CodeBookNotFound)
)
