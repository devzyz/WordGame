// user/repository.go封装用户表数据库访问逻辑，包括用户基础信息、密码和头像资源ID更新
package user

import (
	"context"
	"database/sql"
	"errors"
	"time"

	"github.com/jackc/pgx/v5"
	"github.com/jackc/pgx/v5/pgconn"
	"github.com/jackc/pgx/v5/pgxpool"
)

// Repository定义用户模块需要的数据访问能力
// Service只依赖这个接口不直接关心底层是PostgreSQL还是其他数据库
type Repository interface {
	Create(username string, password string) (*User, error)
	FindUserByID(id int64) (*User, error)
	FindUserByUsername(username string) (*User, error)
	UpdatePasswordByID(id int64, password string) error
	UpdatePasswordByUsername(username string, password string) error
	UpdateIconResourceID(userID int64, resourceID int64) error
	CreateRefreshToken(userID int64, tokenHash string, expiresAt time.Time) error
	FindRefreshToken(tokenHash string) (*RefreshToken, error)
	RevokeRefreshToken(tokenHash string) error
	RevokeRefreshTokensByUserID(userID int64) error
}

// postgres的数据库，内部使用pgxpool连接池
type PostgresRepository struct {
	pool *pgxpool.Pool
}

// NewPostgresRepository创建PostgreSQL用户仓库
func NewPostgresRepository(pool *pgxpool.Pool) *PostgresRepository {
	return &PostgresRepository{pool: pool}
}

// Create向users表插入新用户并返回数据库生成的用户ID
func (repo *PostgresRepository) Create(username string, password string) (*User, error) {
	const query = `
		INSERT INTO users (username, password)
		VALUES ($1, $2)
		RETURNING id, username, password, icon_resource_id
	`

	u := &User{}
	// 用于执行查询，参数分别为上下文信息，查询语句，用户名，密码
	err := repo.pool.QueryRow(context.Background(), query, username, password).
		Scan(&u.ID, &u.Username, &u.Password, &u.IconResourceID) // 用于将查询的返回值，进行赋值

	if err != nil {
		// 检查错误码，如果是用户名重复的错误码，则返回用户名重复
		if isUniqueUsername(err) {
			return nil, ErrUserExists
		}

		return nil, err
	}

	return u, nil
}

// FindUserByID根据用户ID查询用户
func (repo *PostgresRepository) FindUserByID(id int64) (*User, error) {
	const query = `
		SELECT id, username, password, icon_resource_id
		FROM users
		WHERE id = $1
	`

	// 执行查询
	u := &User{}
	err := repo.pool.QueryRow(context.Background(), query, id).
		Scan(&u.ID, &u.Username, &u.Password, &u.IconResourceID)

	// 如果有错误
	if err != nil {
		if errors.Is(err, pgx.ErrNoRows) {
			return nil, ErrUserNoExists
		}

		return nil, err
	}

	return u, nil
}

// FindUserByUsername根据用户名查询用户
// 第二个值返回查询错误码
func (repo *PostgresRepository) FindUserByUsername(username string) (*User, error) {
	const query = `
		SELECT id, username, password, icon_resource_id
		FROM users
		WHERE username = $1
	`

	// 执行查询
	u := &User{}
	err := repo.pool.QueryRow(context.Background(), query, username).
		Scan(&u.ID, &u.Username, &u.Password, &u.IconResourceID)

	if err != nil {
		if errors.Is(err, pgx.ErrNoRows) {
			return nil, ErrUserNoExists
		}

		return nil, err
	}

	return u, nil
}

/*
 * UpdatePasswordByID根据用户ID更新密码
 * @param id 用户ID
 * @param password 加密后的密码
 */
func (repo *PostgresRepository) UpdatePasswordByID(id int64, password string) error {
	const query = `
		UPDATE users
		SET password = $1, updated_at = NOW()
		WHERE id = $2
	`

	commandTag, err := repo.pool.Exec(context.Background(), query, password, id)
	if err != nil {
		return err
	}
	if commandTag.RowsAffected() == 0 {
		return ErrUserNoExists
	}

	return nil
}

/*
 * UpdatePasswordByUsername根据用户名更新密码
 * @param username 用户名
 * @param password 加密后的密码
 */
func (repo *PostgresRepository) UpdatePasswordByUsername(username string, password string) error {
	const query = `
		UPDATE users
		SET password = $1, updated_at = NOW()
		WHERE username = $2
	`

	commandTag, err := repo.pool.Exec(context.Background(), query, password, username)
	if err != nil {
		return err
	}
	if commandTag.RowsAffected() == 0 {
		return ErrUserNoExists
	}

	return nil
}

/*
 * UpdateIconResourceID更新用户当前图标资源ID
 * @param userID 用户ID
 * @param resourceID 图标资源ID
 */
func (repo *PostgresRepository) UpdateIconResourceID(userID int64, resourceID int64) error {
	const query = `
		UPDATE users
		SET icon_resource_id = $1, updated_at = NOW()
		WHERE id = $2
	`

	commandTag, err := repo.pool.Exec(context.Background(), query, resourceID, userID)
	if err != nil {
		return err
	}
	if commandTag.RowsAffected() == 0 {
		return ErrUserNoExists
	}

	return nil
}

/*
 * CreateRefreshToken保存刷新令牌哈希
 * @param userID 用户ID
 * @param tokenHash 刷新令牌哈希
 * @param expiresAt 过期时间
 */
func (repo *PostgresRepository) CreateRefreshToken(userID int64, tokenHash string, expiresAt time.Time) error {
	const query = `
		INSERT INTO refresh_tokens (user_id, token_hash, expires_at)
		VALUES ($1, $2, $3)
	`

	_, err := repo.pool.Exec(context.Background(), query, userID, tokenHash, expiresAt)
	return err
}

/*
 * FindRefreshToken根据刷新令牌哈希查询令牌记录
 * @param tokenHash 刷新令牌哈希
 */
func (repo *PostgresRepository) FindRefreshToken(tokenHash string) (*RefreshToken, error) {
	const query = `
		SELECT id, user_id, token_hash, expires_at, revoked_at, created_at, updated_at
		FROM refresh_tokens
		WHERE token_hash = $1
	`

	token := &RefreshToken{}
	var revokedAt sql.NullTime
	err := repo.pool.QueryRow(context.Background(), query, tokenHash).
		Scan(&token.ID, &token.UserID, &token.TokenHash, &token.ExpiresAt, &revokedAt, &token.CreatedAt, &token.UpdatedAt)
	if err != nil {
		if errors.Is(err, pgx.ErrNoRows) {
			return nil, ErrRefreshTokenInvalid
		}

		return nil, err
	}
	if revokedAt.Valid {
		token.RevokedAt = &revokedAt.Time
	}

	return token, nil
}

/*
 * RevokeRefreshToken吊销刷新令牌
 * @param tokenHash 刷新令牌哈希
 */
func (repo *PostgresRepository) RevokeRefreshToken(tokenHash string) error {
	const query = `
		UPDATE refresh_tokens
		SET revoked_at = NOW(), updated_at = NOW()
		WHERE token_hash = $1 AND revoked_at IS NULL
	`

	_, err := repo.pool.Exec(context.Background(), query, tokenHash)
	return err
}

/*
 * RevokeRefreshTokensByUserID吊销指定用户的所有刷新令牌
 * @param userID 用户ID
 */
func (repo *PostgresRepository) RevokeRefreshTokensByUserID(userID int64) error {
	const query = `
		UPDATE refresh_tokens
		SET revoked_at = NOW(), updated_at = NOW()
		WHERE user_id = $1 AND revoked_at IS NULL
	`

	_, err := repo.pool.Exec(context.Background(), query, userID)
	return err
}

// isUniqueViolation判断PostgreSQL错误是否为唯一约束冲突
// users.username 重复时会触发这个错误 todo... // 用户重复后，可提醒客户端
func isUniqueUsername(err error) bool {
	var pgErr *pgconn.PgError
	return errors.As(err, &pgErr) && pgErr.Code == "23505"
}
