// resource/storage.go封装服务端本地文件存储能力，后续切换对象存储时优先替换该层
package resource

import (
	"io"
	"os"
	"path/filepath"
	"strings"
)

// LocalStorage负责将资源文件保存到服务端本地目录
type LocalStorage struct {
	root string // 资源存储根目录
}

/*
 * NewLocalStorage创建本地资源存储
 * @param root 资源存储根目录
 */
func NewLocalStorage(root string) *LocalStorage {
	return &LocalStorage{root: root}
}

/*
 * Save保存资源文件
 * @param storageKey 资源相对路径
 * @param reader 文件内容读取器
 */
func (s *LocalStorage) Save(storageKey string, reader io.Reader) error {
	fullPath := s.FullPath(storageKey)
	if err := os.MkdirAll(filepath.Dir(fullPath), 0755); err != nil {
		return err
	}

	file, err := os.Create(fullPath)
	if err != nil {
		return err
	}
	defer file.Close()

	_, err = io.Copy(file, reader)
	return err
}

/*
 * Open打开资源文件
 * @param storageKey 资源相对路径
 */
func (s *LocalStorage) Open(storageKey string) (*os.File, error) {
	return os.Open(s.FullPath(storageKey))
}

/*
 * FullPath返回资源文件完整路径
 * @param storageKey 资源相对路径
 */
func (s *LocalStorage) FullPath(storageKey string) string {
	cleanKey := filepath.Clean(storageKey)
	cleanKey = strings.TrimPrefix(cleanKey, string(filepath.Separator))
	return filepath.Join(s.root, cleanKey)
}
