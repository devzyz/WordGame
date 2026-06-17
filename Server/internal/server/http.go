// server/http.go负责创建GinHTTP服务并组装各业务模块依赖
package server

import (
	"context"
	"log"

	"wordgame/internal/book"
	"wordgame/internal/competition"
	"wordgame/internal/config"
	"wordgame/internal/infra/db"
	"wordgame/internal/middleware"
	"wordgame/internal/resource"
	"wordgame/internal/user"

	"github.com/gin-gonic/gin"
)

// NewHttpServer创建Gin HTTP 服务，并完成数据库、Repository、Service、Handler 的依赖组装
func NewHttpServer() *gin.Engine {
	r := gin.Default()

	// 拿取到数据库配置
	config := config.Load()
	// 创建数据库
	dbPool, err := db.NewPostgresPool(context.Background(), config)
	if err != nil {
		log.Fatalf("connect postgres failed: %v", err)
	}

	// 创建资源服务，头像、音频等文件都通过这个模块统一管理
	resourceRepository := resource.NewPostgresRepository(dbPool)
	resourceStorage := resource.NewLocalStorage(config.Storage.Root)
	resourceService := resource.NewService(resourceRepository, resourceStorage)

	// 创建用户服务
	userRepository := user.NewPostgresRepository(dbPool)
	userService := user.NewService(userRepository, resourceService)
	userHandler := user.NewHandler(userService)

	// 创建书籍、单词服务
	bookRepository := book.NewPostgresRepository(dbPool)
	bookService := book.NewService(bookRepository)
	bookHandler := book.NewHandler(bookService)

	// 创建竞赛服务
	competitionRepository := competition.NewPostgresRepository(dbPool)
	competitionService := competition.NewService(competitionRepository)
	competitionHandler := competition.NewHandler(competitionService)

	r.GET("/ping", userHandler.Ping)

	api := r.Group("/api/v1")

	{
		user.RegisterRoutes(api, middleware.JWTAuth(), userHandler)
		book.RegisterRoutes(api, middleware.JWTAuth(), bookHandler)
		competition.RegisterRoutes(api, middleware.JWTAuth(), competitionHandler)
	}

	return r
}
