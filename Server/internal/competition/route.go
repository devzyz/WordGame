package competition

import "github.com/gin-gonic/gin"

/*
 * RegisterRoutes注册天梯赛模块HTTP路由
 * @param r Gin路由组
 * @param authMiddleware JWT鉴权中间件
 * @param handler 天梯赛HTTP处理器
 */
func RegisterRoutes(r *gin.RouterGroup, authMiddleware gin.HandlerFunc, handler *Handler) {
	authGroup := r.Group("")
	authGroup.Use(authMiddleware)
	authGroup.POST("/competition/events", handler.GetEvents)
	authGroup.POST("/competition/words", handler.GetEventWords)
	authGroup.POST("/competition/submit", handler.SubmitRecord)
	authGroup.POST("/competition/ranking", handler.GetRanking)
	authGroup.POST("/competition/rating", handler.GetRating)
}
