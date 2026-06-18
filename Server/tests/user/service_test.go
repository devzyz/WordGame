package user_test

import (
	"errors"
	"testing"
	"time"

	"wordgame/internal/auth"
	"wordgame/internal/user"
)

// TestServiceLoginWithJWT 验证登录成功后返回真实JWT。
func TestServiceLoginWithJWT(t *testing.T) {
	service := newTestService()
	_, err := service.Register(user.RegisterRequest{
		Username: "tom",
		Password: "Aa123456!",
	})
	if err != nil {
		t.Fatalf("Register() error = %v", err)
	}

	resp, err := service.Login(user.LoginRequest{
		Username: "tom",
		Password: "Aa123456!",
	})
	if err != nil {
		t.Fatalf("Login() error = %v", err)
	}

	if resp.RefreshToken == "" {
		t.Fatal("Login() refreshToken should not be empty")
	}

	claims, err := auth.ParseToken(resp.AccessToken)
	if err != nil {
		t.Fatalf("ParseToken() error = %v", err)
	}
	if claims.UserID != resp.User.ID {
		t.Fatalf("token user_id = %d, want %d", claims.UserID, resp.User.ID)
	}
	if claims.Username != resp.User.Username {
		t.Fatalf("token username = %q, want %q", claims.Username, resp.User.Username)
	}
}

/*
 * TestServiceRefreshToken验证刷新令牌可以换取新的双Token
 * @param t 测试上下文
 */
func TestServiceRefreshToken(t *testing.T) {
	service := newTestService()
	if _, err := service.Register(user.RegisterRequest{Username: "tom", Password: "Aa123456!"}); err != nil {
		t.Fatalf("Register() error = %v", err)
	}

	loginResp, err := service.Login(user.LoginRequest{Username: "tom", Password: "Aa123456!"})
	if err != nil {
		t.Fatalf("Login() error = %v", err)
	}

	refreshResp, err := service.RefreshToken(user.RefreshTokenRequest{RefreshToken: loginResp.RefreshToken})
	if err != nil {
		t.Fatalf("RefreshToken() error = %v", err)
	}
	if refreshResp.AccessToken == "" || refreshResp.RefreshToken == "" {
		t.Fatal("RefreshToken() should return accessToken and refreshToken")
	}
	if refreshResp.RefreshToken == loginResp.RefreshToken {
		t.Fatal("RefreshToken() should rotate refreshToken")
	}

	claims, err := auth.ParseToken(refreshResp.AccessToken)
	if err != nil {
		t.Fatalf("ParseToken() error = %v", err)
	}
	if claims.UserID != refreshResp.User.ID {
		t.Fatalf("accessToken user_id = %d, want %d", claims.UserID, refreshResp.User.ID)
	}

	if _, err := service.RefreshToken(user.RefreshTokenRequest{RefreshToken: loginResp.RefreshToken}); !errors.Is(err, user.ErrRefreshTokenInvalid) {
		t.Fatalf("RefreshToken() old token error = %v, want %v", err, user.ErrRefreshTokenInvalid)
	}
}

// TestServiceMe 验证可以根据JWT中的用户ID查询当前用户。
func TestServiceMe(t *testing.T) {
	service := newTestService()
	created, err := service.Register(user.RegisterRequest{
		Username: "tom",
		Password: "Aa123456!",
	})
	if err != nil {
		t.Fatalf("Register() error = %v", err)
	}

	got, err := service.Me(created.ID)
	if err != nil {
		t.Fatalf("Me() error = %v", err)
	}
	if got.ID != created.ID {
		t.Fatalf("Me() user id = %d, want %d", got.ID, created.ID)
	}
}

type fakeRepository struct {
	nextID        int64
	nextRefreshID int64
	byID          map[int64]*user.User
	byName        map[string]*user.User
	refreshTokens map[string]*user.RefreshToken
}

func newTestService() *user.Service {
	return user.NewService(newFakeRepository())
}

func newFakeRepository() *fakeRepository {
	return &fakeRepository{
		nextID:        1,
		nextRefreshID: 1,
		byID:          make(map[int64]*user.User),
		byName:        make(map[string]*user.User),
		refreshTokens: make(map[string]*user.RefreshToken),
	}
}

func (repo *fakeRepository) Create(username string, password string) (*user.User, error) {
	u := &user.User{
		ID:       repo.nextID,
		Username: username,
		Password: password,
	}

	repo.byID[u.ID] = u
	repo.byName[u.Username] = u
	repo.nextID++

	return u, nil
}

func (repo *fakeRepository) FindUserByID(id int64) (*user.User, error) {
	u, ok := repo.byID[id]
	if !ok {
		return nil, user.ErrUserNoExists
	}

	return u, nil
}

func (repo *fakeRepository) FindUserByUsername(username string) (*user.User, error) {
	u, ok := repo.byName[username]
	if !ok {
		return nil, user.ErrUserNoExists
	}

	return u, nil
}

func (repo *fakeRepository) UpdatePasswordByID(id int64, password string) error {
	u, ok := repo.byID[id]
	if !ok {
		return user.ErrUserNoExists
	}

	u.Password = password
	return nil
}

func (repo *fakeRepository) UpdatePasswordByUsername(username string, password string) error {
	u, ok := repo.byName[username]
	if !ok {
		return user.ErrUserNoExists
	}

	u.Password = password
	return nil
}

func (repo *fakeRepository) UpdateIconResourceID(userID int64, resourceID int64) error {
	u, ok := repo.byID[userID]
	if !ok {
		return user.ErrUserNoExists
	}

	u.IconResourceID = resourceID
	return nil
}

func (repo *fakeRepository) CreateRefreshToken(userID int64, tokenHash string, expiresAt time.Time) error {
	now := time.Now()
	repo.refreshTokens[tokenHash] = &user.RefreshToken{
		ID:        repo.nextRefreshID,
		UserID:    userID,
		TokenHash: tokenHash,
		ExpiresAt: expiresAt,
		CreatedAt: now,
		UpdatedAt: now,
	}
	repo.nextRefreshID++
	return nil
}

func (repo *fakeRepository) FindRefreshToken(tokenHash string) (*user.RefreshToken, error) {
	token, ok := repo.refreshTokens[tokenHash]
	if !ok {
		return nil, user.ErrRefreshTokenInvalid
	}

	return token, nil
}

func (repo *fakeRepository) RevokeRefreshToken(tokenHash string) error {
	token, ok := repo.refreshTokens[tokenHash]
	if !ok {
		return nil
	}

	now := time.Now()
	token.RevokedAt = &now
	token.UpdatedAt = now
	return nil
}

func (repo *fakeRepository) RevokeRefreshTokensByUserID(userID int64) error {
	now := time.Now()
	for _, token := range repo.refreshTokens {
		if token.UserID == userID && token.RevokedAt == nil {
			token.RevokedAt = &now
			token.UpdatedAt = now
		}
	}

	return nil
}

func TestServiceLoginFailed(t *testing.T) {
	service := newTestService()

	_, err := service.Login(user.LoginRequest{
		Username: "tom",
		Password: "Aa123456!",
	})
	if !errors.Is(err, user.ErrUserNoExists) {
		t.Fatalf("Login() error = %v, want %v", err, user.ErrUserNoExists)
	}

	if _, err := service.Register(user.RegisterRequest{Username: "tom", Password: "Aa123456!"}); err != nil {
		t.Fatalf("Register() error = %v", err)
	}

	_, err = service.Login(user.LoginRequest{
		Username: "tom",
		Password: "wrong-password",
	})
	if !errors.Is(err, user.ErrLoginFailed) {
		t.Fatalf("Login() error = %v, want %v", err, user.ErrLoginFailed)
	}
}

func TestServiceRegisterValidation(t *testing.T) {
	service := newTestService()

	tests := []user.RegisterRequest{
		{Username: "tom", Password: "1"},
		{Username: "tom123", Password: "Aa123456!"},
		{Username: "abcdefghijklmnopqrstuvwxyzabcde", Password: "Aa123456!"},
	}

	for _, tt := range tests {
		if _, err := service.Register(tt); !errors.Is(err, user.ErrPasswordInvalid) {
			t.Fatalf("Register(%+v) error = %v, want %v", tt, err, user.ErrPasswordInvalid)
		}
	}
}

/*
 * TestServiceChangePassword验证登录用户可以修改密码
 * @param t 测试上下文
 */
func TestServiceChangePassword(t *testing.T) {
	service := newTestService()
	created, err := service.Register(user.RegisterRequest{
		Username: "tom",
		Password: "Aa123456!",
	})
	if err != nil {
		t.Fatalf("Register() error = %v", err)
	}

	err = service.ChangePassword(created.ID, user.ChangePasswordRequest{
		OldPassword:     "Aa123456!",
		NewPassword:     "Bb123456!",
		ConfirmPassword: "Bb123456!",
	})
	if err != nil {
		t.Fatalf("ChangePassword() error = %v", err)
	}

	if _, err := service.Login(user.LoginRequest{Username: "tom", Password: "Aa123456!"}); !errors.Is(err, user.ErrLoginFailed) {
		t.Fatalf("Login() old password error = %v, want %v", err, user.ErrLoginFailed)
	}
	if _, err := service.Login(user.LoginRequest{Username: "tom", Password: "Bb123456!"}); err != nil {
		t.Fatalf("Login() new password error = %v", err)
	}
}

func TestServiceChangePasswordRevokesRefreshTokens(t *testing.T) {
	service := newTestService()
	created, err := service.Register(user.RegisterRequest{
		Username: "tom",
		Password: "Aa123456!",
	})
	if err != nil {
		t.Fatalf("Register() error = %v", err)
	}

	loginResp, err := service.Login(user.LoginRequest{Username: "tom", Password: "Aa123456!"})
	if err != nil {
		t.Fatalf("Login() error = %v", err)
	}

	err = service.ChangePassword(created.ID, user.ChangePasswordRequest{
		OldPassword:     "Aa123456!",
		NewPassword:     "Bb123456!",
		ConfirmPassword: "Bb123456!",
	})
	if err != nil {
		t.Fatalf("ChangePassword() error = %v", err)
	}

	if _, err := service.RefreshToken(user.RefreshTokenRequest{RefreshToken: loginResp.RefreshToken}); !errors.Is(err, user.ErrRefreshTokenInvalid) {
		t.Fatalf("RefreshToken() after password change error = %v, want %v", err, user.ErrRefreshTokenInvalid)
	}
}

/*
 * TestServiceResetPassword验证忘记密码可以重置密码
 * @param t 测试上下文
 */
func TestServiceResetPassword(t *testing.T) {
	service := newTestService()
	if _, err := service.Register(user.RegisterRequest{Username: "tom", Password: "Aa123456!"}); err != nil {
		t.Fatalf("Register() error = %v", err)
	}

	err := service.ResetPassword(user.ResetPasswordRequest{
		Username:        "tom",
		NewPassword:     "Bb123456!",
		ConfirmPassword: "Bb123456!",
	})
	if err != nil {
		t.Fatalf("ResetPassword() error = %v", err)
	}

	if _, err := service.Login(user.LoginRequest{Username: "tom", Password: "Bb123456!"}); err != nil {
		t.Fatalf("Login() reset password error = %v", err)
	}
}

func TestServiceResetPasswordRevokesRefreshTokens(t *testing.T) {
	service := newTestService()
	if _, err := service.Register(user.RegisterRequest{Username: "tom", Password: "Aa123456!"}); err != nil {
		t.Fatalf("Register() error = %v", err)
	}

	loginResp, err := service.Login(user.LoginRequest{Username: "tom", Password: "Aa123456!"})
	if err != nil {
		t.Fatalf("Login() error = %v", err)
	}

	err = service.ResetPassword(user.ResetPasswordRequest{
		Username:        "tom",
		NewPassword:     "Bb123456!",
		ConfirmPassword: "Bb123456!",
	})
	if err != nil {
		t.Fatalf("ResetPassword() error = %v", err)
	}

	if _, err := service.RefreshToken(user.RefreshTokenRequest{RefreshToken: loginResp.RefreshToken}); !errors.Is(err, user.ErrRefreshTokenInvalid) {
		t.Fatalf("RefreshToken() after password reset error = %v, want %v", err, user.ErrRefreshTokenInvalid)
	}
}
