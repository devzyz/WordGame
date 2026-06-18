package auth_test

import (
	"errors"
	"testing"
	"time"

	"wordgame/internal/auth"
	"wordgame/internal/config"

	"github.com/golang-jwt/jwt/v5"
)

// TestGenerateAndParseToken 验证JWT可以正常生成并解析出用户信息。
func TestGenerateAndParseToken(t *testing.T) {
	token, err := auth.GenerateToken(1, "tom")
	if err != nil {
		t.Fatalf("GenerateToken() error = %v", err)
	}
	if token == "" {
		t.Fatal("GenerateToken() token should not be empty")
	}

	claims, err := auth.ParseToken(token)
	if err != nil {
		t.Fatalf("ParseToken() error = %v", err)
	}
	if claims.UserID != 1 {
		t.Fatalf("ParseToken() user_id = %d, want 1", claims.UserID)
	}
	if claims.Username != "tom" {
		t.Fatalf("ParseToken() username = %q, want %q", claims.Username, "tom")
	}
}

// TestParseInvalidToken 验证无效JWT会解析失败。
func TestParseInvalidToken(t *testing.T) {
	if _, err := auth.ParseToken("invalid-token"); err == nil {
		t.Fatal("ParseToken() error is nil, want error")
	}
}

/*
 * TestParseExpiredToken验证过期JWT会解析失败
 * @param t 测试上下文
 */
func TestParseExpiredToken(t *testing.T) {
	cfg := config.Load()
	now := time.Now()
	claims := auth.Token{
		UserID:   1,
		Username: "tom",
		RegisteredClaims: jwt.RegisteredClaims{
			IssuedAt:  jwt.NewNumericDate(now.Add(-2 * time.Hour)),
			ExpiresAt: jwt.NewNumericDate(now.Add(-1 * time.Hour)),
		},
	}

	token := jwt.NewWithClaims(jwt.SigningMethodHS256, claims)
	tokenString, err := token.SignedString([]byte(cfg.JWT.Secret))
	if err != nil {
		t.Fatalf("SignedString() error = %v", err)
	}

	if _, err := auth.ParseToken(tokenString); !errors.Is(err, auth.ErrTokenExpired) {
		t.Fatalf("ParseToken() error = %v, want %v", err, auth.ErrTokenExpired)
	}
}
