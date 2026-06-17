package book

import (
	"errors"

	common "wordgame/internal/common"
	apperr "wordgame/internal/common/error"
	"wordgame/internal/middleware"

	"github.com/gin-gonic/gin"
)

// Handler负责处理单词书模块HTTP请求
type Handler struct {
	service *Service
}

/*
 * NewHandler创建单词书模块HTTPHandler
 * @param service 单词书业务服务
 */
func NewHandler(service *Service) *Handler {
	return &Handler{service: service}
}

/*
 * GetBooks获取官方单词书列表
 * @param c Gin请求上下文
 */
func (h *Handler) GetBooks(c *gin.Context) {
	var req BookListRequest
	// 客户端列表参数统一从JSON请求体读取
	if err := c.ShouldBindJSON(&req); err != nil {
		common.FailureError(c, apperr.ErrSystemBadRequest)
		return
	}

	resp, err := h.service.GetBooks(req)
	if err != nil {
		// 官方词书列表查询失败时不暴露内部细节
		common.FailureError(c, apperr.ErrSystemInternalError)
		return
	}

	common.Success(c, resp)
}

/*
 * GetUserBooks获取当前用户已经绑定的单词书列表
 * @param c Gin请求上下文
 */
func (h *Handler) GetUserBooks(c *gin.Context) {
	var req UserBookListRequest
	// 客户端同步参数统一从JSON请求体读取
	if err := c.ShouldBindJSON(&req); err != nil {
		common.FailureError(c, apperr.ErrSystemBadRequest)
		return
	}

	userID, ok := getContextUserID(c)
	if !ok {
		common.FailureError(c, apperr.ErrSystemUnauthorized)
		return
	}

	resp, err := h.service.GetUserBooks(userID, req)
	if err != nil {
		// 用户词书同步失败时不暴露内部细节
		common.FailureError(c, apperr.ErrSystemInternalError)
		return
	}

	common.Success(c, resp)
}

/*
 * GetBook获取单词书元信息
 * @param c Gin请求上下文
 */
func (h *Handler) GetBook(c *gin.Context) {
	var req BookRequest
	// 将JSON请求体绑定到BookRequest，客户端参数不再从路径中读取
	if err := c.ShouldBindJSON(&req); err != nil {
		common.FailureError(c, apperr.ErrSystemBadRequest)
		return
	}

	// 单词书ID必须是正数，避免无效请求进入业务层
	if req.BookID <= 0 {
		common.FailureError(c, apperr.ErrSystemBadRequest)
		return
	}

	book, err := h.service.GetBook(req)
	if err != nil {
		// 单词书不存在时返回明确的业务错误码
		if errors.Is(err, ErrBookNotFound) {
			common.FailureError(c, apperr.ErrBookNotFound)
			return
		}

		// 其他错误不暴露内部细节
		common.FailureError(c, apperr.ErrSystemInternalError)
		return
	}

	// 成功时只返回单词书元信息
	common.Success(c, ToBookResponse(book))
}

/*
 * GetBookWords分页获取单词书内的单词
 * @param c Gin请求上下文
 */
func (h *Handler) GetBookWords(c *gin.Context) {
	var req BookWordsRequest
	// 将JSON请求体绑定到BookWordsRequest，分页参数也统一放在请求体中
	if err := c.ShouldBindJSON(&req); err != nil {
		common.FailureError(c, apperr.ErrSystemBadRequest)
		return
	}

	// 单词书ID必须是正数，limit和offset交给service层统一修正
	if req.BookID <= 0 {
		common.FailureError(c, apperr.ErrSystemBadRequest)
		return
	}

	userID, ok := getContextUserID(c)
	if !ok {
		common.FailureError(c, apperr.ErrSystemUnauthorized)
		return
	}

	resp, err := h.service.GetUserBookWords(userID, req)
	if err != nil {
		// 单词书不存在时不继续查询分页数据
		if errors.Is(err, ErrBookNotFound) {
			common.FailureError(c, apperr.ErrBookNotFound)
			return
		}

		// 数据库等未知错误统一转为系统内部错误
		common.FailureError(c, apperr.ErrSystemInternalError)
		return
	}

	// 成功时返回分页元信息和当前页单词数据
	common.Success(c, resp)
}

/*
 * BindUserBook绑定当前用户和单词书
 * @param c Gin请求上下文
 */
func (h *Handler) BindUserBook(c *gin.Context) {
	var req BindUserBookRequest
	// 客户端绑定参数统一从JSON请求体读取
	if err := c.ShouldBindJSON(&req); err != nil {
		common.FailureError(c, apperr.ErrSystemBadRequest)
		return
	}

	// 单词书ID必须是正数，避免无效绑定进入业务层
	if req.BookID <= 0 {
		common.FailureError(c, apperr.ErrSystemBadRequest)
		return
	}

	userID, ok := getContextUserID(c)
	if !ok {
		common.FailureError(c, apperr.ErrSystemUnauthorized)
		return
	}

	if err := h.service.BindUserBook(userID, req); err != nil {
		// 单词书不存在时返回明确的业务错误码
		if errors.Is(err, ErrBookNotFound) {
			common.FailureError(c, apperr.ErrBookNotFound)
			return
		}

		// 其他错误不暴露内部细节
		common.FailureError(c, apperr.ErrSystemInternalError)
		return
	}

	common.Success(c, gin.H{})
}

/*
 * UnbindUserBook解绑当前用户和单词书
 * @param c Gin请求上下文
 */
func (h *Handler) UnbindUserBook(c *gin.Context) {
	var req UnbindUserBookRequest
	// 客户端解绑参数统一从JSON请求体读取
	if err := c.ShouldBindJSON(&req); err != nil {
		common.FailureError(c, apperr.ErrSystemBadRequest)
		return
	}

	// 单词书ID必须是正数，避免无效解绑进入业务层
	if req.BookID <= 0 {
		common.FailureError(c, apperr.ErrSystemBadRequest)
		return
	}

	userID, ok := getContextUserID(c)
	if !ok {
		common.FailureError(c, apperr.ErrSystemUnauthorized)
		return
	}

	if err := h.service.UnbindUserBook(userID, req); err != nil {
		// 单词书不存在时返回明确的业务错误码
		if errors.Is(err, ErrBookNotFound) {
			common.FailureError(c, apperr.ErrBookNotFound)
			return
		}

		// 其他错误不暴露内部细节
		common.FailureError(c, apperr.ErrSystemInternalError)
		return
	}

	common.Success(c, gin.H{})
}

/*
 * UploadBookWordChanges上传当前用户本地单词变更
 * @param c Gin请求上下文
 */
func (h *Handler) UploadBookWordChanges(c *gin.Context) {
	var req UploadBookWordChangesRequest
	// 客户端上传变更统一从JSON请求体读取
	if err := c.ShouldBindJSON(&req); err != nil {
		common.FailureError(c, apperr.ErrSystemBadRequest)
		return
	}

	userID, ok := getContextUserID(c)
	if !ok {
		common.FailureError(c, apperr.ErrSystemUnauthorized)
		return
	}

	resp, err := h.service.UploadBookWordChanges(userID, req)
	if err != nil {
		if errors.Is(err, ErrBookChangeInvalid) {
			common.FailureError(c, apperr.ErrSystemBadRequest)
			return
		}

		common.FailureError(c, apperr.ErrSystemInternalError)
		return
	}

	common.Success(c, resp)
}

/*
 * getContextUserID读取当前登录用户ID
 * @param c Gin请求上下文
 */
func getContextUserID(c *gin.Context) (int64, bool) {
	userIDValue, ok := c.Get(middleware.ContextUserID)
	if !ok {
		return 0, false
	}

	userID, ok := userIDValue.(int64)
	return userID, ok && userID > 0
}
