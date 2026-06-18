// user/handler.go处理用户模块HTTP请求，包括注册登录、密码修改和用户图标接口
package user

import (
	"errors"
	"net/http"

	common "wordgame/internal/common"
	apperr "wordgame/internal/common/error"
	"wordgame/internal/middleware"
	"wordgame/internal/resource"

	"github.com/gin-gonic/gin"
)

// Handler 负责处理用户模块的HTTP请求
type Handler struct {
	service *Service
}

// NewHandler创建用户模块的 HTTP Handler
func NewHandler(service *Service) *Handler {
	return &Handler{service: service}
}

// Ping 是健康检查接口，用于确认服务是否正常启动
func (h *Handler) Ping(c *gin.Context) {
	common.Success(c, gin.H{"message": "pong"})
}

// 处理用户注册请求
func (h *Handler) Register(c *gin.Context) {
	// 定义注册请求的request
	var req RegisterRequest
	// 将上下文中的json信息解析到req中
	if err := c.ShouldBindJSON(&req); err != nil {
		common.FailureError(c, apperr.ErrSystemBadRequest)
		return
	}

	// 调用service的register
	u, err := h.service.Register(req)
	if err != nil {
		if errors.Is(err, ErrUserExists) {
			common.FailureError(c, apperr.ErrUserExists)
			return
		}
		if errors.Is(err, ErrPasswordInvalid) {
			common.FailureError(c, apperr.ErrSystemBadRequest)
			return
		}

		common.FailureError(c, apperr.ErrSystemInternalError)
		return
	}

	common.Success(c, ToUserResponse(u))
}

// Login处理用户登录请求
func (h *Handler) Login(c *gin.Context) {
	// 定义登录请求的request
	var req LoginRequest
	if err := c.ShouldBindJSON(&req); err != nil {
		common.FailureError(c, apperr.ErrSystemBadRequest)
		return
	}

	// 调用service的方法处理登录
	u, err := h.service.Login(req)
	if err != nil {
		if errors.Is(err, ErrUserNoExists) {
			common.FailureError(c, apperr.ErrUserNotExists)
			return
		}

		if errors.Is(err, ErrLoginFailed) {
			common.FailureError(c, apperr.ErrUserAuthIncorrectPassword)
			return
		}

		common.FailureError(c, apperr.ErrSystemInternalError)
		return
	}

	common.Success(c, u)
}

/*
 * RefreshToken处理访问令牌刷新请求
 * @param c Gin请求上下文
 */
func (h *Handler) RefreshToken(c *gin.Context) {
	var req RefreshTokenRequest
	if err := c.ShouldBindJSON(&req); err != nil {
		common.FailureError(c, apperr.ErrSystemBadRequest)
		return
	}

	resp, err := h.service.RefreshToken(req)
	if err != nil {
		if errors.Is(err, ErrRefreshTokenInvalid) {
			common.FailureError(c, apperr.ErrUserRefreshTokenInvalid)
			return
		}

		common.FailureError(c, apperr.ErrSystemInternalError)
		return
	}

	common.Success(c, resp)
}

// Me返回当前登录用户信息，用来验证带有鉴权的token请求才会成功
func (h *Handler) Me(c *gin.Context) {
	// 取到请求信息中的user_id字段
	user_id, ok := c.Get(middleware.ContextUserID)
	if !ok {
		common.FailureError(c, apperr.ErrSystemUnauthorized)
		return
	}

	// 转为int
	userID, ok := user_id.(int64)
	if !ok {
		common.FailureError(c, apperr.ErrSystemUnauthorized)
		return
	}

	// 调用service中的方法
	u, err := h.service.MeResponse(userID)
	if err != nil {
		common.FailureError(c, apperr.ErrSystemUnauthorized)
		return
	}

	common.Success(c, u)
}

/*
 * UploadIcon处理当前登录用户图标上传请求
 * @param c Gin请求上下文
 */
func (h *Handler) UploadIcon(c *gin.Context) {
	// 取到鉴权中的用户信息
	userID, ok := getContextUserID(c)
	if !ok {
		common.FailureError(c, apperr.ErrSystemUnauthorized)
		return
	}

	fileHeader, err := c.FormFile("file")
	if err != nil {
		common.FailureError(c, apperr.ErrSystemBadRequest)
		return
	}

	resp, err := h.service.UploadIcon(userID, fileHeader)
	if err != nil {
		writeUserIconError(c, err)
		return
	}

	common.Success(c, resp)
}

/*
 * DownloadIcon下载当前登录用户图标
 * @param c Gin请求上下文
 */
func (h *Handler) DownloadIcon(c *gin.Context) {
	userID, ok := getContextUserID(c)
	if !ok {
		common.FailureError(c, apperr.ErrSystemUnauthorized)
		return
	}

	meta, reader, err := h.service.OpenIcon(userID)
	if err != nil {
		writeUserIconError(c, err)
		return
	}
	defer reader.Close()

	// 资源下载成功时直接返回二进制内容，失败时仍走统一JSON错误结构
	c.DataFromReader(http.StatusOK, meta.SizeBytes, meta.ContentType, reader, nil)
}

/*
 * ChangePassword处理当前登录用户修改密码请求
 * @param c Gin请求上下文
 */
func (h *Handler) ChangePassword(c *gin.Context) {
	var req ChangePasswordRequest
	if err := c.ShouldBindJSON(&req); err != nil {
		common.FailureError(c, apperr.ErrSystemBadRequest)
		return
	}

	// 取到鉴权中的用户信息
	userID, ok := getContextUserID(c)
	if !ok {
		common.FailureError(c, apperr.ErrSystemUnauthorized)
		return
	}

	// 修改密码
	if err := h.service.ChangePassword(userID, req); err != nil {
		writeUserPasswordError(c, err)
		return
	}

	common.Success(c, gin.H{})
}

/*
 * ResetPassword处理忘记密码重置请求
 * @param c Gin请求上下文
 */
func (h *Handler) ResetPassword(c *gin.Context) {
	var req ResetPasswordRequest
	if err := c.ShouldBindJSON(&req); err != nil {
		common.FailureError(c, apperr.ErrSystemBadRequest)
		return
	}

	if err := h.service.ResetPassword(req); err != nil {
		writeUserPasswordError(c, err)
		return
	}

	common.Success(c, gin.H{})
}

/*
 * getContextUserID读取当前登录用户ID
 * @param c Gin请求上下文
 */
func getContextUserID(c *gin.Context) (int64, bool) {
	// 获取鉴权信息中的id
	userIDValue, ok := c.Get(middleware.ContextUserID)
	if !ok {
		return 0, false
	}

	userID, ok := userIDValue.(int64)
	return userID, ok && userID > 0
}

/*
 * writeUserPasswordError写入用户密码相关错误响应
 * @param c Gin请求上下文
 * @param err 业务错误
 */
func writeUserPasswordError(c *gin.Context, err error) {
	if errors.Is(err, ErrLoginFailed) {
		common.FailureError(c, apperr.ErrUserAuthIncorrectPassword)
		return
	}
	if errors.Is(err, ErrUserNoExists) {
		common.FailureError(c, apperr.ErrUserNotExists)
		return
	}
	if errors.Is(err, ErrPasswordInvalid) {
		common.FailureError(c, apperr.ErrSystemBadRequest)
		return
	}

	common.FailureError(c, apperr.ErrSystemInternalError)
}

/*
 * writeUserIconError写入用户图标相关错误响应
 * @param c Gin请求上下文
 * @param err 业务错误
 */
func writeUserIconError(c *gin.Context, err error) {
	if errors.Is(err, resource.ErrResourceInvalidType) {
		common.FailureError(c, apperr.ErrResourceInvalidType)
		return
	}
	if errors.Is(err, resource.ErrResourceUploadFail) {
		common.FailureError(c, apperr.ErrResourceUploadFail)
		return
	}
	if errors.Is(err, resource.ErrResourceNotFound) || errors.Is(err, ErrIconNotFound) {
		common.FailureError(c, apperr.ErrResourceNotFound)
		return
	}
	if errors.Is(err, resource.ErrResourceForbidden) {
		common.FailureError(c, apperr.ErrSystemUnauthorized)
		return
	}

	common.FailureError(c, apperr.ErrSystemInternalError)
}
