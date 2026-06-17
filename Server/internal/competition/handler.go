package competition

import (
	"errors"

	common "wordgame/internal/common"
	apperr "wordgame/internal/common/error"
	"wordgame/internal/middleware"

	"github.com/gin-gonic/gin"
)

// Handler负责处理天梯赛模块HTTP请求
type Handler struct {
	service *Service // 天梯赛业务服务
}

/*
 * NewHandler创建天梯赛模块HTTPHandler
 * @param service 天梯赛业务服务
 */
func NewHandler(service *Service) *Handler {
	return &Handler{service: service}
}

/*
 * GetEvents获取天梯赛比赛列表
 * @param c Gin请求上下文
 */
func (h *Handler) GetEvents(c *gin.Context) {
	var req EventListRequest
	if err := c.ShouldBindJSON(&req); err != nil {
		common.FailureError(c, apperr.ErrSystemBadRequest)
		return
	}

	resp, err := h.service.GetEvents(req)
	if err != nil {
		common.FailureError(c, apperr.ErrSystemInternalError)
		return
	}

	common.Success(c, resp)
}

/*
 * GetEventWords获取天梯赛比赛单词
 * @param c Gin请求上下文
 */
func (h *Handler) GetEventWords(c *gin.Context) {
	var req EventWordsRequest
	if err := c.ShouldBindJSON(&req); err != nil {
		common.FailureError(c, apperr.ErrSystemBadRequest)
		return
	}

	resp, err := h.service.GetEventWords(req)
	if err != nil {
		writeCompetitionError(c, err)
		return
	}

	common.Success(c, resp)
}

/*
 * SubmitRecord提交天梯赛比赛成绩
 * @param c Gin请求上下文
 */
func (h *Handler) SubmitRecord(c *gin.Context) {
	var req SubmitRecordRequest
	if err := c.ShouldBindJSON(&req); err != nil {
		common.FailureError(c, apperr.ErrSystemBadRequest)
		return
	}

	userID, ok := getContextUserID(c)
	if !ok {
		common.FailureError(c, apperr.ErrSystemUnauthorized)
		return
	}

	resp, err := h.service.SubmitRecord(userID, req)
	if err != nil {
		writeCompetitionError(c, err)
		return
	}

	common.Success(c, resp)
}

/*
 * GetRanking获取天梯赛排行榜
 * @param c Gin请求上下文
 */
func (h *Handler) GetRanking(c *gin.Context) {
	var req RankingRequest
	if err := c.ShouldBindJSON(&req); err != nil {
		common.FailureError(c, apperr.ErrSystemBadRequest)
		return
	}

	resp, err := h.service.GetRanking(req)
	if err != nil {
		writeCompetitionError(c, err)
		return
	}

	common.Success(c, resp)
}

/*
 * GetRating获取当前用户竞赛分
 * @param c Gin请求上下文
 */
func (h *Handler) GetRating(c *gin.Context) {
	var req RatingRequest
	if err := c.ShouldBindJSON(&req); err != nil {
		common.FailureError(c, apperr.ErrSystemBadRequest)
		return
	}

	userID, ok := getContextUserID(c)
	if !ok {
		common.FailureError(c, apperr.ErrSystemUnauthorized)
		return
	}

	resp, err := h.service.GetRating(userID)
	if err != nil {
		writeCompetitionError(c, err)
		return
	}

	common.Success(c, resp)
}

/*
 * writeCompetitionError写入天梯赛业务错误响应
 * @param c Gin请求上下文
 * @param err 业务错误
 */
func writeCompetitionError(c *gin.Context, err error) {
	if errors.Is(err, ErrCompetitionEventNotFound) {
		common.FailureError(c, apperr.ErrCompetitionEventNotFound)
		return
	}
	if errors.Is(err, ErrCompetitionRecordInvalid) {
		common.FailureError(c, apperr.ErrCompetitionRecordInvalid)
		return
	}

	common.FailureError(c, apperr.ErrSystemInternalError)
}

/*
 * getContextUserID读取当前登录用户ID
 * @param c Gin请求上下文
 */
func getContextUserID(c *gin.Context) (int64, bool) {
	value, ok := c.Get(middleware.ContextUserID)
	if !ok {
		return 0, false
	}

	userID, ok := value.(int64)
	return userID, ok && userID > 0
}
