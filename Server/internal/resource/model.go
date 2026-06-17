// resource/model.go定义资源模块的领域模型和通用常量，图标、音频、图片等资源都复用该模型
package resource

import "time"

const (
	ResourceTypeIcon      = "icon"    // 用户图标资源
	ResourceScopePrivate  = "private" // 用户私有资源
	ResourceStatusNormal  = 1         // 资源正常状态
	ResourceStatusDeleted = 2         // 资源删除状态
)

// Resource表示服务端统一资源元信息
type Resource struct {
	ID           int64     // 资源ID
	OwnerUserID  int64     // 资源归属用户ID
	ResourceType string    // 资源类型
	StorageScope string    // 资源访问范围
	StorageKey   string    // 资源存储相对路径
	OriginalName string    // 原始文件名
	ContentType  string    // MIME类型
	Extension    string    // 文件扩展名
	SizeBytes    int64     // 文件大小
	SHA256       string    // 内容SHA256
	Version      int       // 资源版本
	Status       int16     // 资源状态
	CreatedAt    time.Time // 创建时间
	UpdatedAt    time.Time // 更新时间
}
