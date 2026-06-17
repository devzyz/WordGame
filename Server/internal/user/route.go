package user

import "github.com/gin-gonic/gin"

// RegisterRoutes注册用户模块相关的HTTP路由
func RegisterRoutes(r *gin.RouterGroup, authMiddleware gin.HandlerFunc, handler *Handler) {
	r.POST("/user/register", handler.Register)
	r.POST("/user/login", handler.Login)
	r.POST("/user/refresh_token", handler.RefreshToken)
	r.POST("/user/reset_password", handler.ResetPassword)

	authGroup := r.Group("")
	authGroup.Use(authMiddleware)
	authGroup.GET("/user/me", handler.Me)
	authGroup.POST("/user/change_password", handler.ChangePassword)
	authGroup.POST("/user/icon/upload", handler.UploadIcon)
	authGroup.GET("/user/icon/download", handler.DownloadIcon)
}
