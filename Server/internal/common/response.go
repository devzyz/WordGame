package common

import (
	"net/http"

	apperr "wordgame/internal/common/error"

	"github.com/gin-gonic/gin"
)

// Response 表示接口统一返回结构
type Response struct {
	Code    int    `json:"code"`    // 业务状态码
	Message string `json:"message"` // 业务提示信息
	Data    any    `json:"data"`    // 业务响应数据
}

/*
 * Success 返回成功响应
 * @param c Gin请求上下文
 * @param data 响应数据
 */
func Success(c *gin.Context, data any) {
	c.JSON(http.StatusOK, Response{
		Code:    int(apperr.CodeSuccess),
		Message: apperr.CodeSuccess.Message(),
		Data:    data,
	})
}

/*
 * Failure返回业务失败响应
 * @param c Gin请求上下文
 * @param status 保留的HTTP状态码参数
 * @param code 业务错误码
 */
func Failure(c *gin.Context, status int, code apperr.ErrorCodes) {
	c.JSON(http.StatusOK, Response{
		Code:    int(code),
		Message: code.Message(),
		Data:    nil,
	})
}

/*
 * FailureError 返回应用层错误对应的失败响应
 * @param c Gin请求上下文
 * @param err 应用层错误
 */
func FailureError(c *gin.Context, err *apperr.AppError) {
	if err == nil {
		err = apperr.ErrSystemInternalError
	}

	Failure(c, err.Status, err.Code)
}
