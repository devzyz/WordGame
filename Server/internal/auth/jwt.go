package auth

import (
	"crypto/rand"
	"crypto/sha256"
	"encoding/base64"
	"encoding/hex"
	"errors"
	"fmt"
	"time"

	"wordgame/internal/config"

	"github.com/golang-jwt/jwt/v5"
)

var (
	ErrTokenExpired = errors.New("token expired") // Token已过期
	ErrTokenInvalid = errors.New("token invalid") // Token无效
)

const (
	defaultAccessTokenMinutes = 30 // 默认访问令牌有效分钟数
	defaultRefreshTokenHours  = 72 // 默认刷新令牌有效小时数
	refreshTokenBytes         = 32 // 刷新令牌随机字节数
)

// Token表示JWT中的业务Claims
type Token struct {
	UserID   int64  `json:"user_id"`  // 用户ID
	Username string `json:"username"` // 用户名
	jwt.RegisteredClaims
}

/*
 * GenerateAccessToken根据用户ID和用户名生成访问令牌
 * @param userID 用户ID
 * @param username 用户名
 */
func GenerateAccessToken(userID int64, username string) (string, error) {
	return generateToken(userID, username, time.Now(), AccessTokenDuration())
}

/*
 * GenerateToken根据用户ID和用户名生成JWTToken
 * @param userID 用户ID
 * @param username 用户名
 */
func GenerateToken(userID int64, username string) (string, error) {
	return GenerateAccessToken(userID, username)
}

/*
 * GenerateRefreshToken生成刷新令牌明文
 */
func GenerateRefreshToken() (string, error) {
	buffer := make([]byte, refreshTokenBytes)
	if _, err := rand.Read(buffer); err != nil {
		return "", err
	}

	return base64.RawURLEncoding.EncodeToString(buffer), nil
}

/*
 * HashRefreshToken计算刷新令牌哈希
 * @param token 刷新令牌明文
 */
func HashRefreshToken(token string) string {
	sum := sha256.Sum256([]byte(token))
	return hex.EncodeToString(sum[:])
}

/*
 * AccessTokenDuration从配置管理config中读取访问令牌有效期
 */
func AccessTokenDuration() time.Duration {
	minutes := config.Load().JWT.AccessExpireMinutes
	if minutes <= 0 {
		minutes = defaultAccessTokenMinutes
	}

	return time.Duration(minutes) * time.Minute
}

/*
 * RefreshTokenDuration从配置管理config中读取刷新令牌有效期
 */
func RefreshTokenDuration() time.Duration {
	hours := config.Load().JWT.RefreshExpireHours
	if hours <= 0 {
		hours = defaultRefreshTokenHours
	}

	return time.Duration(hours) * time.Hour
}

/*
 * generateToken根据指定签发时间和有效期生成JWTToken
 * @param userID 用户ID
 * @param username 用户名
 * @param now 签发时间
 * @param expireDuration 有效期
 */
func generateToken(userID int64, username string, now time.Time, expireDuration time.Duration) (string, error) {
	cfg := config.Load()
	// 构造payload
	Token := Token{
		UserID:   userID,
		Username: username,
		RegisteredClaims: jwt.RegisteredClaims{
			IssuedAt:  jwt.NewNumericDate(now),
			ExpiresAt: jwt.NewNumericDate(now.Add(expireDuration)),
		},
	}

	// 结合header + payload构造一个token
	token := jwt.NewWithClaims(jwt.SigningMethodHS256, Token)
	// header + payload + signature
	return token.SignedString([]byte(cfg.JWT.Secret)) // 构造得到鉴权token
}

/*
 * ParseToken解析并校验JWT
 * @param tokenString JWT字符串
 */
func ParseToken(tokenString string) (*Token, error) {
	cfg := config.Load()
	claims := &Token{}

	// 解析得到token
	token, err := jwt.ParseWithClaims(
		tokenString,
		claims,
		func(token *jwt.Token) (any, error) {
			if token.Method.Alg() != jwt.SigningMethodHS256.Alg() {
				return nil, ErrTokenInvalid
			}

			return []byte(cfg.JWT.Secret), nil
		},
		jwt.WithExpirationRequired(),
		jwt.WithIssuedAt(),
	)
	if err != nil {
		if errors.Is(err, jwt.ErrTokenExpired) {
			return nil, ErrTokenExpired
		}

		return nil, fmt.Errorf("%w: %v", ErrTokenInvalid, err)
	}

	if !token.Valid {
		return nil, ErrTokenInvalid
	}

	if claims.ExpiresAt == nil {
		return nil, ErrTokenInvalid
	}

	// 这里显式检查过期时间，确保访问令牌超过配置有效期后必须刷新
	if !time.Now().Before(claims.ExpiresAt.Time) {
		return nil, ErrTokenExpired
	}

	return claims, nil
}
