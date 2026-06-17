// resource/dto.go定义资源模块的接口响应结构，负责把内部资源模型转换为客户端可用的JSON数据
package resource

/* --------------- 返回资源元信息 ---------------*/

// ResourceResponse表示资源元信息响应
type ResourceResponse struct {
	ID           int64  `json:"id"`           // 资源ID
	ResourceType string `json:"resourceType"` // 资源类型
	StorageScope string `json:"storageScope"` // 资源访问范围
	ContentType  string `json:"contentType"`  // MIME类型
	SizeBytes    int64  `json:"sizeBytes"`    // 文件大小
	SHA256       string `json:"sha256"`       // 内容SHA256
	Version      int    `json:"version"`      // 资源版本
	UpdatedAt    string `json:"updatedAt"`    // 更新时间
}

/*
 * ToResourceResponse转换资源元信息响应
 * @param r 资源模型
 */
func ToResourceResponse(r *Resource) ResourceResponse {
	return ResourceResponse{
		ID:           r.ID,
		ResourceType: r.ResourceType,
		StorageScope: r.StorageScope,
		ContentType:  r.ContentType,
		SizeBytes:    r.SizeBytes,
		SHA256:       r.SHA256,
		Version:      r.Version,
		UpdatedAt:    r.UpdatedAt.Format("2006-01-02 15:04:05"),
	}
}
