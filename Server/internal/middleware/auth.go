package middleware

import (
	"strings"

	"wordgame/internal/auth"
	common "wordgame/internal/common"
	apperr "wordgame/internal/common/error"

	"github.com/gin-gonic/gin"
)

const (
	ContextUserID   = "user_id"  // payload中的userid
	ContextUsername = "username" // payload中的username
)

// JWTAuth是Gin鉴权中间件
// 它会从Authorization请求头中读取Bearer Token，解析成功后把用户信息写入Context
func JWTAuth() gin.HandlerFunc {
	return func(c *gin.Context) {
		//拿取到bearer头部
		tokenString := bearerToken(c.GetHeader("Authorization"))
		if tokenString == "" {
			common.FailureError(c, apperr.ErrSystemUnauthorized)
			c.Abort()
			return
		}
		// 解析token串
		claims, err := auth.ParseToken(tokenString)
		if err != nil {
			common.FailureError(c, apperr.ErrSystemUnauthorized)
			c.Abort()
			return
		}

		// 将当前token拿到的userId和username放入上下文c中
		c.Set(ContextUserID, claims.UserID)
		c.Set(ContextUsername, claims.Username)
		c.Next()
	}
}

// bearerToken 从Authorization头中提取Bearer Token
func bearerToken(header string) string {
	const prefix = "Bearer "
	if !strings.HasPrefix(header, prefix) {
		return ""
	}

	return strings.TrimSpace(strings.TrimPrefix(header, prefix))
}
