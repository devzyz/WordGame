// user/dto.go定义用户模块请求和响应结构，登录和用户信息响应会携带头像资源元信息
package user

import "wordgame/internal/resource"

// RegisterRequest 是注册接口的请求参数。
type RegisterRequest struct {
	Username string `json:"username" binding:"required"` // 用户名
	Password string `json:"password" binding:"required"` // 密码
}

// LoginRequest 是登录接口的请求参数。
type LoginRequest struct {
	Username string `json:"username" binding:"required"` // 用户名
	Password string `json:"password" binding:"required"` // 密码
}

// RefreshTokenRequest表示刷新访问令牌请求参数
type RefreshTokenRequest struct {
	RefreshToken string `json:"refreshToken" binding:"required"` // 刷新令牌
}

// ChangePasswordRequest表示修改密码请求参数
type ChangePasswordRequest struct {
	OldPassword     string `json:"oldPassword" binding:"required"`     // 原始密码
	NewPassword     string `json:"newPassword" binding:"required"`     // 更新后的密码
	ConfirmPassword string `json:"confirmPassword" binding:"required"` // 确认密码
}

// ResetPasswordRequest表示忘记密码重置请求参数
type ResetPasswordRequest struct {
	Username        string `json:"username" binding:"required"`        // 用户名
	NewPassword     string `json:"newPassword" binding:"required"`     // 新密码
	ConfirmPassword string `json:"confirmPassword" binding:"required"` // 确认密码
}

// LoginResponse 是登录成功后的响应数据
type LoginResponse struct {
	AccessToken  string       `json:"accessToken"`  // 访问令牌
	RefreshToken string       `json:"refreshToken"` // 刷新令牌
	User         UserResponse `json:"user"`         // 用户信息
}

// UserResponse是返回给前端的用户信息
// 不包含密码hash，避免泄露敏感字段
type UserResponse struct {
	ID       int64         `json:"id"`       // 用户ID
	Username string        `json:"username"` // 用户名
	Icon     *IconResponse `json:"icon"`     // 用户图标资源信息
}

// IconResponse表示用户图标资源信息
type IconResponse struct {
	ResourceID  int64  `json:"resourceId"`  // 图标资源ID
	SHA256      string `json:"sha256"`      // 图标资源SHA256
	Version     int    `json:"version"`     // 图标资源版本
	ContentType string `json:"contentType"` // 图标资源MIME类型
	UpdatedAt   string `json:"updatedAt"`   // 图标更新时间
}

// UploadIconResponse表示图标上传响应
type UploadIconResponse struct {
	Icon IconResponse `json:"icon"` // 上传后的图标资源信息
}

// ToUserResponse 将内部 User 模型转换成安全的前端响应结构。
func ToUserResponse(u *User) UserResponse {
	return UserResponse{
		ID:       u.ID,
		Username: u.Username,
	}
}

/*
 * ToUserResponseWithIcon转换带图标的用户响应结构
 * @param u 用户模型
 * @param icon 图标资源模型
 */
func ToUserResponseWithIcon(u *User, icon *resource.Resource) UserResponse {
	resp := ToUserResponse(u)
	if icon != nil {
		resp.Icon = ToIconResponse(icon)
	}

	return resp
}

/*
 * ToIconResponse转换图标资源响应结构
 * @param icon 图标资源模型
 */
func ToIconResponse(icon *resource.Resource) *IconResponse {
	if icon == nil {
		return nil
	}

	return &IconResponse{
		ResourceID:  icon.ID,
		SHA256:      icon.SHA256,
		Version:     icon.Version,
		ContentType: icon.ContentType,
		UpdatedAt:   icon.UpdatedAt.Format("2006-01-02 15:04:05"),
	}
}
