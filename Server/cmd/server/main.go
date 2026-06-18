package main

import (
	"wordgame/internal/config"
	server "wordgame/internal/server"
)

// main 是后端服务入口，负责创建 HTTP 服务并监听端口。
func main() {
	cfg := config.Load()
	r := server.NewHttpServer()
	r.Run(":" + cfg.Server.Port)
}
