package db

import (
	"context"
	"errors"

	"wordgame/internal/config"

	"github.com/jackc/pgx/v5/pgxpool"
)

// 数据库连接错误配置
var (
	ErrorParseConfig = errors.New("url parse config failure")
	ErrorCreatePool  = errors.New("create pool failure")
	ErrorPing        = errors.New("postgre ping failure")
)

// NewPostgresPool 根据配置创建 PostgreSQL 连接池。
// 启动时会先 Ping 数据库，确保配置正确且数据库可连接。
func NewPostgresPool(ctx context.Context, config config.Config) (*pgxpool.Pool, error) {
	// 解析数据库连接配置
	poolConfig, err := pgxpool.ParseConfig(config.PostgresURL())
	if err != nil {
		return nil, ErrorParseConfig
	}

	// 创建连接池
	pool, err := pgxpool.NewWithConfig(ctx, poolConfig)
	if err != nil {
		return nil, ErrorCreatePool
	}

	// 查看是否连接成功
	if err := pool.Ping(ctx); err != nil {
		pool.Close()
		return nil, ErrorPing
	}

	return pool, nil
}
