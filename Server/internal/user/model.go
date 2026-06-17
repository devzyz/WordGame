package user

import "time"

// User 是用户在系统内部的领域模型
// Password 对应数据库中的 password 字段
// 当前保存的是服务端 bcrypt 加密后的结果，不应该保存明文密码
type User struct {
	ID             int64
	Username       string
	Password       string
	IconResourceID int64
}

// RefreshToken表示服务端保存的刷新令牌元信息
type RefreshToken struct {
	ID        int64      // 刷新令牌记录ID
	UserID    int64      // 令牌归属用户ID
	TokenHash string     // 刷新令牌哈希值
	ExpiresAt time.Time  // 刷新令牌过期时间
	RevokedAt *time.Time // 刷新令牌吊销时间
	CreatedAt time.Time  // 创建时间
	UpdatedAt time.Time  // 更新时间
}
