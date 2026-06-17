package book

import "github.com/gin-gonic/gin"

/*
 * RegisterRoutes注册单词书模块HTTP路由
 * @param r Gin路由组
 * @param authMiddleware JWT鉴权中间件
 * @param handler 单词书HTTP处理器
 */
func RegisterRoutes(r *gin.RouterGroup, authMiddleware gin.HandlerFunc, handler *Handler) {
	// 单词书拉取接口先统一要求JWT鉴权
	authGroup := r.Group("")
	authGroup.Use(authMiddleware)
	// 客户端业务参数统一通过JSON请求体传递
	authGroup.POST("/book/list", handler.GetBooks)
	authGroup.POST("/book/user_books", handler.GetUserBooks)
	authGroup.POST("/book/bind", handler.BindUserBook)
	authGroup.POST("/book/unbind", handler.UnbindUserBook)
	// 用户单词级变更暂时不启用，后续需要支持用户自定义翻译或删除单词时再恢复
	// authGroup.POST("/book/upload_changes", handler.UploadBookWordChanges)
	authGroup.POST("/book/info", handler.GetBook)
	authGroup.POST("/book/all_words", handler.GetBookWords)
}
