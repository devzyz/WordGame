// resource/service.go封装资源上传、下载、权限校验和本地存储编排逻辑，后续音频等资源也从这里扩展
package resource

import (
	"bytes"
	"crypto/sha256"
	"encoding/hex"
	"errors"
	"fmt"
	"io"
	"mime/multipart"
	"path/filepath"
	"strings"
	"time"
)

const (
	maxIconBytes = 2 << 20 // 图标最大2MB
)

// 资源模块业务错误
var (
	ErrResourceInvalidType = errors.New("resource type invalid")
	ErrResourceUploadFail  = errors.New("resource upload failed")
	ErrResourceNotFound    = errors.New("resource not found")
	ErrResourceForbidden   = errors.New("resource forbidden")
)

// Service负责资源模块业务逻辑
type Service struct {
	repo    Repository    // 资源仓库
	storage *LocalStorage // 本地资源存储
}

/*
 * NewService创建资源业务服务
 * @param repo 资源仓库
 * @param storage 本地资源存储
 */
func NewService(repo Repository, storage *LocalStorage) *Service {
	return &Service{repo: repo, storage: storage}
}

/*
 * SaveIcon保存用户图标资源
 * @param userID 用户ID
 * @param header 上传文件头
 */
func (s *Service) SaveIcon(userID int64, header *multipart.FileHeader) (*Resource, error) {
	if userID <= 0 || header == nil {
		return nil, ErrResourceUploadFail
	}

	// 图标先做大小限制，避免异常文件占用过多内存和磁盘
	if header.Size <= 0 || header.Size > maxIconBytes {
		return nil, ErrResourceUploadFail
	}

	contentType := header.Header.Get("Content-Type")
	extension := strings.ToLower(filepath.Ext(header.Filename))
	// 类型校验同时参考MIME和扩展名，兼容客户端上传时MIME不准确的情况
	if !isSupportedIcon(contentType, extension) {
		return nil, ErrResourceInvalidType
	}

	file, err := header.Open()
	if err != nil {
		return nil, err
	}
	defer file.Close()

	// 上传内容先读取到内存，便于同时计算hash和写入存储
	content, err := io.ReadAll(io.LimitReader(file, maxIconBytes+1))
	if err != nil {
		return nil, err
	}
	if int64(len(content)) != header.Size || int64(len(content)) > maxIconBytes {
		return nil, ErrResourceUploadFail
	}

	hashBytes := sha256.Sum256(content)
	shaValue := hex.EncodeToString(hashBytes[:])

	// 同一用户同一资源类型使用递增版本，客户端可据此判断资源是否更新
	version, err := s.repo.NextVersion(userID, ResourceTypeIcon)
	if err != nil {
		return nil, err
	}

	storageKey := buildStorageKey(ResourceTypeIcon, userID, shaValue, extension)
	// 文件先写入存储，再保存元信息，避免数据库存在但文件缺失
	if err := s.storage.Save(storageKey, bytes.NewReader(content)); err != nil {
		return nil, err
	}

	return s.repo.Create(&Resource{
		OwnerUserID:  userID,
		ResourceType: ResourceTypeIcon,
		StorageScope: ResourceScopePrivate,
		StorageKey:   storageKey,
		OriginalName: header.Filename,
		ContentType:  normalizeContentType(contentType, extension),
		Extension:    extension,
		SizeBytes:    int64(len(content)),
		SHA256:       shaValue,
		Version:      version,
		Status:       ResourceStatusNormal,
	})
}

/*
 * OpenUserResource打开当前用户可访问的资源
 * @param userID 用户ID
 * @param resourceID 资源ID
 */
func (s *Service) OpenUserResource(userID int64, resourceID int64) (*Resource, io.ReadCloser, error) {
	r, err := s.repo.FindByID(resourceID)
	if err != nil {
		return nil, nil, err
	}

	// 私有资源只能由归属用户访问，后续公开资源可以在这里扩展权限规则
	if r.StorageScope == ResourceScopePrivate && r.OwnerUserID != userID {
		return nil, nil, ErrResourceForbidden
	}

	// 权限校验通过后才打开文件，避免暴露私有资源路径
	file, err := s.storage.Open(r.StorageKey)
	if err != nil {
		return nil, nil, err
	}

	return r, file, nil
}

/*
 * GetResourceMeta获取当前用户可访问的资源元信息
 * @param userID 用户ID
 * @param resourceID 资源ID
 */
func (s *Service) GetResourceMeta(userID int64, resourceID int64) (*Resource, error) {
	r, err := s.repo.FindByID(resourceID)
	if err != nil {
		return nil, err
	}

	if r.StorageScope == ResourceScopePrivate && r.OwnerUserID != userID {
		return nil, ErrResourceForbidden
	}

	return r, nil
}

/*
 * isSupportedIcon判断图标文件类型是否支持
 * @param contentType MIME类型
 * @param extension 文件扩展名
 */
func isSupportedIcon(contentType string, extension string) bool {
	switch normalizeContentType(contentType, extension) {
	case "image/png", "image/jpeg", "image/webp":
		return true
	default:
		return false
	}
}

/*
 * normalizeContentType规范化资源MIME类型
 * @param contentType 上传请求中的MIME类型
 * @param extension 文件扩展名
 */
func normalizeContentType(contentType string, extension string) string {
	if contentType != "" && contentType != "application/octet-stream" {
		return contentType
	}

	switch extension {
	case ".png":
		return "image/png"
	case ".jpg", ".jpeg":
		return "image/jpeg"
	case ".webp":
		return "image/webp"
	default:
		return "application/octet-stream"
	}
}

/*
 * buildStorageKey生成资源存储相对路径
 * @param resourceType 资源类型
 * @param userID 用户ID
 * @param shaValue 内容SHA256
 * @param extension 文件扩展名
 */
func buildStorageKey(resourceType string, userID int64, shaValue string, extension string) string {
	date := time.Now().Format("20060102")
	return fmt.Sprintf("%s/%d/%s/%s%s", resourceType, userID, date, shaValue, extension)
}
