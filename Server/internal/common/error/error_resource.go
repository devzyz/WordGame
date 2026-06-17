package apperr

import "net/http"

// 资源模块错误码第二三位为04
const (
	CodeResourceInvalidType ErrorCodes = 20401 // 资源类型不支持
	CodeResourceUploadFail  ErrorCodes = 20402 // 资源上传失败
	CodeResourceNotFound    ErrorCodes = 20403 // 资源不存在
)

var (
	ErrResourceInvalidType = NewAppError(http.StatusBadRequest, CodeResourceInvalidType)
	ErrResourceUploadFail  = NewAppError(http.StatusInternalServerError, CodeResourceUploadFail)
	ErrResourceNotFound    = NewAppError(http.StatusNotFound, CodeResourceNotFound)
)
