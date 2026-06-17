// resource/repository.go封装资源元信息的数据库访问逻辑，业务层不直接拼接资源SQL
package resource

import (
	"context"
	"errors"

	"github.com/jackc/pgx/v5"
	"github.com/jackc/pgx/v5/pgxpool"
)

// Repository定义资源模块需要的数据访问能力
type Repository interface {
	Create(resource *Resource) (*Resource, error)
	FindByID(id int64) (*Resource, error)
	NextVersion(ownerUserID int64, resourceType string) (int, error)
}

// PostgresRepository是资源模块PostgreSQL仓库
type PostgresRepository struct {
	pool *pgxpool.Pool // PostgreSQL连接池
}

/*
 * NewPostgresRepository创建资源模块PostgreSQL仓库
 * @param pool PostgreSQL连接池
 */
func NewPostgresRepository(pool *pgxpool.Pool) *PostgresRepository {
	return &PostgresRepository{pool: pool}
}

/*
 * Create创建资源元信息
 * @param resource 待创建的资源模型
 */
func (repo *PostgresRepository) Create(resource *Resource) (*Resource, error) {
	const query = `
		INSERT INTO resources (
			owner_user_id, resource_type, storage_scope, storage_key, original_name,
			content_type, extension, size_bytes, sha256, version, status
		)
		VALUES ($1, $2, $3, $4, $5, $6, $7, $8, $9, $10, $11)
		RETURNING id, owner_user_id, resource_type, storage_scope, storage_key, original_name,
			content_type, extension, size_bytes, sha256, version, status, created_at, updated_at
	`

	created := &Resource{}
	err := repo.pool.QueryRow(
		context.Background(),
		query,
		resource.OwnerUserID,
		resource.ResourceType,
		resource.StorageScope,
		resource.StorageKey,
		resource.OriginalName,
		resource.ContentType,
		resource.Extension,
		resource.SizeBytes,
		resource.SHA256,
		resource.Version,
		resource.Status,
	).Scan(
		&created.ID,
		&created.OwnerUserID,
		&created.ResourceType,
		&created.StorageScope,
		&created.StorageKey,
		&created.OriginalName,
		&created.ContentType,
		&created.Extension,
		&created.SizeBytes,
		&created.SHA256,
		&created.Version,
		&created.Status,
		&created.CreatedAt,
		&created.UpdatedAt,
	)
	if err != nil {
		return nil, err
	}

	return created, nil
}

/*
 * FindByID根据资源ID查询资源元信息
 * @param id 资源ID
 */
func (repo *PostgresRepository) FindByID(id int64) (*Resource, error) {
	const query = `
		SELECT id, owner_user_id, resource_type, storage_scope, storage_key, original_name,
			content_type, extension, size_bytes, sha256, version, status, created_at, updated_at
		FROM resources
		WHERE id = $1 AND status = $2
	`

	r := &Resource{}
	err := repo.pool.QueryRow(context.Background(), query, id, ResourceStatusNormal).
		Scan(
			&r.ID,
			&r.OwnerUserID,
			&r.ResourceType,
			&r.StorageScope,
			&r.StorageKey,
			&r.OriginalName,
			&r.ContentType,
			&r.Extension,
			&r.SizeBytes,
			&r.SHA256,
			&r.Version,
			&r.Status,
			&r.CreatedAt,
			&r.UpdatedAt,
		)
	if err != nil {
		if errors.Is(err, pgx.ErrNoRows) {
			return nil, ErrResourceNotFound
		}

		return nil, err
	}

	return r, nil
}

/*
 * NextVersion获取同一用户同一资源类型的下一个版本号
 * @param ownerUserID 资源归属用户ID
 * @param resourceType 资源类型
 */
func (repo *PostgresRepository) NextVersion(ownerUserID int64, resourceType string) (int, error) {
	const query = `
		SELECT COALESCE(MAX(version), 0) + 1
		FROM resources
		WHERE owner_user_id = $1 AND resource_type = $2
	`

	var version int
	if err := repo.pool.QueryRow(context.Background(), query, ownerUserID, resourceType).Scan(&version); err != nil {
		return 0, err
	}

	return version, nil
}
