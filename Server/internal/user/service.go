// user/service.go封装用户模块业务逻辑，并组合资源服务完成用户头像绑定
package user

import (
	"errors"
	"io"
	"mime/multipart"
	"regexp"
	"strings"
	"time"

	"wordgame/internal/auth"
	"wordgame/internal/resource"

	"golang.org/x/crypto/bcrypt"
)

// 用户模块业务错误
var (
	ErrUserNoExists        = errors.New("user not exists")
	ErrUserExists          = errors.New("user exists")
	ErrLoginFailed         = errors.New("login failed")
	ErrPasswordInvalid     = errors.New("password invalid")
	ErrIconNotFound        = errors.New("icon not found")
	ErrRefreshTokenInvalid = errors.New("refresh token invalid")
)

const (
	maxUsernameLength = 30
	minPasswordLength = 8
	maxPasswordLength = 15
)

var passwordPattern = regexp.MustCompile(`^[a-zA-Z0-9_.@!?]+$`)

// Service负责用户模块的业务逻辑
type Service struct {
	repo            Repository
	resourceService *resource.Service
}

// NewService创建用户业务服务
func NewService(repo Repository, resourceService ...*resource.Service) *Service {
	service := &Service{repo: repo}
	if len(resourceService) > 0 {
		service.resourceService = resourceService[0]
	}

	return service
}

// Register完成用户注册逻辑
// 注册时会先检查用户名是否存在，再对密码进行bcrypt加密，最后写入数据库
func (s *Service) Register(req RegisterRequest) (*User, error) {
	if !isValidUsername(req.Username) || !isValidPassword(req.Password) {
		return nil, ErrPasswordInvalid
	}

	// 根据username查找一下，判断是否已经存在
	if _, err := s.repo.FindUserByUsername(req.Username); err == nil {
		return nil, ErrUserExists
	} else if !errors.Is(err, ErrUserNoExists) {
		return nil, err
	}

	// 如果不存在，对密码进行加密
	passwordHash, err := hashPassword(req.Password)
	if err != nil {
		return nil, err
	}

	// 注册
	return s.repo.Create(req.Username, passwordHash)
}

// Login完成用户登录逻辑
// 登录时会根据用户名查找用户，并用bcrypt校验输入密码和数据库中的密码 hash
func (s *Service) Login(req LoginRequest) (*LoginResponse, error) {
	u, err := s.repo.FindUserByUsername(req.Username)
	// 先看看是否能够找到用户
	if err != nil {
		if errors.Is(err, ErrUserNoExists) {
			return nil, ErrUserNoExists
		}

		return nil, err
	}

	// 用户存在时再校验密码，避免未注册账号被误判为密码错误
	if !checkPassword(u.Password, req.Password) {
		return nil, ErrLoginFailed
	}

	// 生成访问令牌和刷新令牌，客户端只持久化刷新令牌
	resp, err := s.issueLoginResponse(u)
	if err != nil {
		return nil, err
	}

	return resp, nil
}

/*
 * RefreshToken使用刷新令牌换取新的访问令牌
 * @param req 刷新令牌请求
 */
func (s *Service) RefreshToken(req RefreshTokenRequest) (*LoginResponse, error) {
	tokenHash := auth.HashRefreshToken(req.RefreshToken)
	stored, err := s.repo.FindRefreshToken(tokenHash)
	if err != nil {
		return nil, ErrRefreshTokenInvalid
	}
	if stored.RevokedAt != nil || !time.Now().Before(stored.ExpiresAt) {
		_ = s.repo.RevokeRefreshToken(tokenHash)
		return nil, ErrRefreshTokenInvalid
	}

	u, err := s.repo.FindUserByID(stored.UserID)
	if err != nil {
		return nil, err
	}

	// 刷新令牌每次使用后都会轮换，旧令牌立即吊销
	if err := s.repo.RevokeRefreshToken(tokenHash); err != nil {
		return nil, err
	}

	// 刷新时沿用原始过期时间，避免用户持续刷新后永远不需要重新登录
	return s.issueLoginResponseWithRefreshExpiresAt(u, stored.ExpiresAt)
}

// Me根据用户ID查询当前登录用户信息
func (s *Service) Me(userID int64) (*User, error) {
	return s.repo.FindUserByID(userID)
}

/*
 * MeResponse根据用户ID查询当前登录用户响应信息
 * @param userID 用户ID
 */
func (s *Service) MeResponse(userID int64) (UserResponse, error) {
	u, err := s.repo.FindUserByID(userID)
	if err != nil {
		return UserResponse{}, err
	}

	return s.toUserResponse(u), nil
}

/*
 * UploadIcon上传并绑定当前用户图标
 * @param userID 用户ID
 * @param header 上传图标文件头
 */
func (s *Service) UploadIcon(userID int64, header *multipart.FileHeader) (*UploadIconResponse, error) {
	if s.resourceService == nil {
		return nil, resource.ErrResourceUploadFail
	}

	icon, err := s.resourceService.SaveIcon(userID, header)
	if err != nil {
		return nil, err
	}

	// 图标资源保存成功后，再更新用户当前图标指针
	if err := s.repo.UpdateIconResourceID(userID, icon.ID); err != nil {
		return nil, err
	}

	return &UploadIconResponse{Icon: *ToIconResponse(icon)}, nil
}

/*
 * OpenIcon打开当前用户图标资源
 * @param userID 用户ID
 */
func (s *Service) OpenIcon(userID int64) (*resource.Resource, io.ReadCloser, error) {
	if s.resourceService == nil {
		return nil, nil, resource.ErrResourceNotFound
	}

	u, err := s.repo.FindUserByID(userID)
	if err != nil {
		return nil, nil, err
	}
	if u.IconResourceID <= 0 {
		return nil, nil, ErrIconNotFound
	}

	return s.resourceService.OpenUserResource(userID, u.IconResourceID)
}

/*
 * ChangePassword修改当前登录用户密码
 * @param userID 用户ID
 * @param req 修改密码请求
 */
func (s *Service) ChangePassword(userID int64, req ChangePasswordRequest) error {
	if req.NewPassword != req.ConfirmPassword {
		return ErrPasswordInvalid
	}
	if !isValidPassword(req.NewPassword) {
		return ErrPasswordInvalid
	}

	u, err := s.repo.FindUserByID(userID)
	if err != nil {
		return err
	}

	// 修改密码必须先校验原始密码，避免登录态被盗后直接覆盖密码
	if !checkPassword(u.Password, req.OldPassword) {
		return ErrLoginFailed
	}

	passwordHash, err := hashPassword(req.NewPassword)
	if err != nil {
		return err
	}

	if err := s.repo.UpdatePasswordByID(userID, passwordHash); err != nil {
		return err
	}

	return s.repo.RevokeRefreshTokensByUserID(userID)
}

/*
 * ResetPassword按用户名重置密码
 * @param req 忘记密码重置请求
 */
func (s *Service) ResetPassword(req ResetPasswordRequest) error {
	if req.NewPassword != req.ConfirmPassword {
		return ErrPasswordInvalid
	}
	if !isValidUsername(req.Username) || !isValidPassword(req.NewPassword) {
		return ErrPasswordInvalid
	}

	// 简化版忘记密码先只校验用户存在，后续可以加验证码或邮件验证
	u, err := s.repo.FindUserByUsername(req.Username)
	if err != nil {
		return err
	}

	passwordHash, err := hashPassword(req.NewPassword)
	if err != nil {
		return err
	}

	if err := s.repo.UpdatePasswordByUsername(req.Username, passwordHash); err != nil {
		return err
	}

	return s.repo.RevokeRefreshTokensByUserID(u.ID)
}

/*
 * toUserResponse转换用户接口响应
 * @param u 用户模型
 */
func (s *Service) toUserResponse(u *User) UserResponse {
	if s.resourceService == nil || u.IconResourceID <= 0 {
		return ToUserResponse(u)
	}

	icon, err := s.resourceService.GetResourceMeta(u.ID, u.IconResourceID)
	if err != nil {
		// 图标元信息缺失不阻断登录，客户端会继续使用默认图标
		return ToUserResponse(u)
	}

	return ToUserResponseWithIcon(u, icon)
}

/*
 * issueLoginResponse签发访问令牌和刷新令牌
 * @param u 用户模型
 */
func (s *Service) issueLoginResponse(u *User) (*LoginResponse, error) {
	return s.issueLoginResponseWithRefreshExpiresAt(u, time.Now().Add(auth.RefreshTokenDuration()))
}

/*
 * issueLoginResponseWithRefreshExpiresAt签发访问令牌和指定过期时间的刷新令牌
 * @param u 用户模型
 * @param refreshExpiresAt 刷新令牌过期时间
 */
func (s *Service) issueLoginResponseWithRefreshExpiresAt(u *User, refreshExpiresAt time.Time) (*LoginResponse, error) {
	accessToken, err := auth.GenerateAccessToken(u.ID, u.Username)
	if err != nil {
		return nil, err
	}

	refreshToken, err := auth.GenerateRefreshToken()
	if err != nil {
		return nil, err
	}

	refreshTokenHash := auth.HashRefreshToken(refreshToken)
	if err := s.repo.CreateRefreshToken(u.ID, refreshTokenHash, refreshExpiresAt); err != nil {
		return nil, err
	}

	return &LoginResponse{
		AccessToken:  accessToken,
		RefreshToken: refreshToken,
		User:         s.toUserResponse(u),
	}, nil
}

// hashPassword使用bcrypt对用户密码进行加密
func hashPassword(password string) (string, error) {
	// 通过bcrypt对用户密码进行加密
	hash, err := bcrypt.GenerateFromPassword([]byte(password), bcrypt.DefaultCost)
	if err != nil {
		return "", err
	}

	return string(hash), nil
}

// checkPassword校验明文密码是否匹配数据库中的bcrypt hash
func checkPassword(passwordHash string, password string) bool {
	return bcrypt.CompareHashAndPassword([]byte(passwordHash), []byte(password)) == nil
}

func isValidUsername(username string) bool {
	if username == "" || len([]rune(username)) > maxUsernameLength {
		return false
	}

	for _, r := range username {
		if r == '_' || (r >= 'a' && r <= 'z') || (r >= 'A' && r <= 'Z') || (r >= '\u4e00' && r <= '\u9fa5') {
			continue
		}
		return false
	}

	return true
}

func isValidPassword(password string) bool {
	if len(password) < minPasswordLength || len(password) > maxPasswordLength {
		return false
	}
	if !passwordPattern.MatchString(password) {
		return false
	}

	categoryCount := 0
	if strings.IndexFunc(password, func(r rune) bool { return r >= 'a' && r <= 'z' }) >= 0 {
		categoryCount++
	}
	if strings.IndexFunc(password, func(r rune) bool { return r >= 'A' && r <= 'Z' }) >= 0 {
		categoryCount++
	}
	if strings.IndexFunc(password, func(r rune) bool { return r >= '0' && r <= '9' }) >= 0 {
		categoryCount++
	}
	if strings.IndexFunc(password, func(r rune) bool {
		return r == '_' || r == '.' || r == '@' || r == '!' || r == '?'
	}) >= 0 {
		categoryCount++
	}

	return categoryCount >= 2
}
