package book

import (
	"context"
	"errors"

	"github.com/jackc/pgx/v5"
	"github.com/jackc/pgx/v5/pgxpool"
)

// Repository定义单词书模块需要的数据访问能力
type Repository interface {
	// FindBooks分页查询启用状态的单词书
	FindBooks(limit int, offset int) ([]Book, error)
	// FindUserBooks分页查询当前用户已经绑定的单词书
	FindUserBooks(userID int64, limit int, offset int) ([]Book, error)
	// FindBookByID根据单词书ID查询单词书
	FindBookByID(bookID int64) (*Book, error)
	// FindBookWords分页查询单词书内的单词
	FindBookWords(bookID int64, limit int, offset int) ([]BookWord, error)
	// FindUserBookWords分页查询合并用户变更后的单词书单词
	FindUserBookWords(userID int64, bookID int64, limit int, offset int) ([]BookWord, error)
	// UpsertUserBook绑定或恢复当前用户的单词书
	UpsertUserBook(userID int64, bookID int64, version int) error
	// DeleteUserBook删除当前用户的单词书绑定
	DeleteUserBook(userID int64, bookID int64) error
	// UserBookExists判断当前用户是否已绑定单词书
	UserBookExists(userID int64, bookID int64) (bool, error)
	// UpsertUserBookWordChanges批量写入用户单词变更
	UpsertUserBookWordChanges(userID int64, changes []BookWordChange) (int, error)
}

// PostgresRepository表示PostgreSQL单词书仓库
type PostgresRepository struct {
	pool *pgxpool.Pool // PostgreSQL连接池
}

/*
 * NewPostgresRepository创建PostgreSQL单词书仓库
 * @param pool PostgreSQL连接池
 */
func NewPostgresRepository(pool *pgxpool.Pool) *PostgresRepository {
	return &PostgresRepository{pool: pool}
}

/*
 * FindBooks分页查询启用状态的单词书
 * @param limit 每页数量
 * @param offset 跳过数量
 */
func (repo *PostgresRepository) FindBooks(limit int, offset int) ([]Book, error) {
	// 只展示启用状态的官方单词书
	const query = `
		SELECT id, title, description, category, language, version, word_count, status, created_at, updated_at
		FROM books
		WHERE status = 1
		ORDER BY id
		LIMIT $1 OFFSET $2
	`

	rows, err := repo.pool.Query(context.Background(), query, limit, offset)
	if err != nil {
		return nil, err
	}
	defer rows.Close()

	// 预分配当前页容量，减少切片扩容
	books := make([]Book, 0, limit)
	for rows.Next() {
		var b Book
		// 将单词书记录扫描到内部模型
		if err := rows.Scan(
			&b.ID,
			&b.Title,
			&b.Description,
			&b.Category,
			&b.Language,
			&b.Version,
			&b.WordCount,
			&b.Status,
			&b.CreatedAt,
			&b.UpdatedAt,
		); err != nil {
			return nil, err
		}

		books = append(books, b)
	}

	// 检查rows遍历过程中延迟出现的错误
	if err := rows.Err(); err != nil {
		return nil, err
	}

	return books, nil
}

/*
 * FindUserBooks分页查询当前用户已经绑定的单词书
 * @param userID 用户ID
 * @param limit 每页数量
 * @param offset 跳过数量
 */
func (repo *PostgresRepository) FindUserBooks(userID int64, limit int, offset int) ([]Book, error) {
	// 只返回用户已启用绑定且词书本身启用的记录
	const query = `
		SELECT b.id, b.title, b.description, b.category, b.language, b.version, b.word_count, b.status, b.created_at, b.updated_at
		FROM user_word_books ub
		INNER JOIN books b ON b.id = ub.book_id
		WHERE ub.user_id = $1 AND ub.status = 1 AND b.status = 1
		ORDER BY ub.updated_at DESC, b.id
		LIMIT $2 OFFSET $3
	`

	rows, err := repo.pool.Query(context.Background(), query, userID, limit, offset)
	if err != nil {
		return nil, err
	}
	defer rows.Close()

	// 预分配当前页容量，减少切片扩容
	books := make([]Book, 0, limit)
	for rows.Next() {
		var b Book
		// 将用户词书记录扫描到内部模型
		if err := rows.Scan(
			&b.ID,
			&b.Title,
			&b.Description,
			&b.Category,
			&b.Language,
			&b.Version,
			&b.WordCount,
			&b.Status,
			&b.CreatedAt,
			&b.UpdatedAt,
		); err != nil {
			return nil, err
		}

		books = append(books, b)
	}

	// 检查rows遍历过程中延迟出现的错误
	if err := rows.Err(); err != nil {
		return nil, err
	}

	return books, nil
}

/*
 * FindBookByID根据单词书ID查询单词书
 * @param bookID 单词书ID
 */
func (repo *PostgresRepository) FindBookByID(bookID int64) (*Book, error) {
	// 只返回启用状态的单词书
	const query = `
		SELECT id, title, description, category, language, version, word_count, status, created_at, updated_at
		FROM books
		WHERE id = $1 AND status = 1
	`

	b := &Book{}
	// QueryRow用于查询单条单词书记录
	err := repo.pool.QueryRow(context.Background(), query, bookID).
		Scan(
			&b.ID,
			&b.Title,
			&b.Description,
			&b.Category,
			&b.Language,
			&b.Version,
			&b.WordCount,
			&b.Status,
			&b.CreatedAt,
			&b.UpdatedAt,
		)
	if err != nil {
		// 没有记录时转换为模块内业务错误
		if errors.Is(err, pgx.ErrNoRows) {
			return nil, ErrBookNotFound
		}

		// 其他数据库错误向上透传
		return nil, err
	}

	return b, nil
}

/*
 * FindBookWords分页查询单词书内的单词
 * @param bookID 单词书ID
 * @param limit 每页数量
 * @param offset 跳过数量
 */
func (repo *PostgresRepository) FindBookWords(bookID int64, limit int, offset int) ([]BookWord, error) {
	// service层已经确认bookID对应的单词书存在，这里不再关联单词书表
	// 当前响应需要word和phonetic，所以仍需要关联words表读取单词基础信息
	const query = `
		SELECT w.id, w.word, w.phonetic, bw.translate
		FROM book_words bw
		INNER JOIN words w ON w.id = bw.word_id
		WHERE bw.book_id = $1
		ORDER BY bw.id
		LIMIT $2 OFFSET $3
	`

	rows, err := repo.pool.Query(context.Background(), query, bookID, limit, offset)
	if err != nil {
		return nil, err
	}
	defer rows.Close()

	// 预分配当前页容量，减少切片扩容
	words := make([]BookWord, 0, limit)
	for rows.Next() {
		var w BookWord
		// 将每一行数据库记录扫描到内部模型
		if err := rows.Scan(&w.WordID, &w.Word, &w.Phonetic, &w.Translate); err != nil {
			return nil, err
		}

		words = append(words, w)
	}

	// 检查rows遍历过程中延迟出现的错误
	if err := rows.Err(); err != nil {
		return nil, err
	}

	return words, nil
}

/*
 * FindUserBookWords分页查询合并用户变更后的单词书单词
 * @param userID 用户ID
 * @param bookID 单词书ID
 * @param limit 每页数量
 * @param offset 跳过数量
 */
func (repo *PostgresRepository) FindUserBookWords(userID int64, bookID int64, limit int, offset int) ([]BookWord, error) {
	_ = userID
	// 用户单词级变更暂时不启用，当前只返回官方词书的基础单词数据
	return repo.FindBookWords(bookID, limit, offset)
}

/*
 * UpsertUserBook绑定或恢复当前用户的单词书
 * @param userID 用户ID
 * @param bookID 单词书ID
 * @param version 客户端已同步到本地的词书版本
 */
func (repo *PostgresRepository) UpsertUserBook(userID int64, bookID int64, version int) error {
	const query = `
		INSERT INTO user_word_books (user_id, book_id, source_type, last_synced_version, status, created_at, updated_at)
		VALUES ($1, $2, 2, $3, 1, NOW(), NOW())
		ON CONFLICT (user_id, book_id)
		DO UPDATE SET
			last_synced_version = EXCLUDED.last_synced_version,
			status = 1,
			updated_at = NOW()
	`

	_, err := repo.pool.Exec(context.Background(), query, userID, bookID, version)
	return err
}

/*
 * DeleteUserBook删除当前用户的单词书绑定
 * @param userID 用户ID
 * @param bookID 单词书ID
 */
func (repo *PostgresRepository) DeleteUserBook(userID int64, bookID int64) error {
	const query = `
		UPDATE user_word_books
		SET status = 2, updated_at = NOW()
		WHERE user_id = $1 AND book_id = $2 AND status = 1
	`

	_, err := repo.pool.Exec(context.Background(), query, userID, bookID)
	return err
}

/*
 * UserBookExists判断当前用户是否已绑定单词书
 * @param userID 用户ID
 * @param bookID 单词书ID
 */
func (repo *PostgresRepository) UserBookExists(userID int64, bookID int64) (bool, error) {
	const query = `
		SELECT 1
		FROM user_word_books
		WHERE user_id = $1 AND book_id = $2 AND status = 1
	`

	var exists int
	err := repo.pool.QueryRow(context.Background(), query, userID, bookID).Scan(&exists)
	if err != nil {
		if errors.Is(err, pgx.ErrNoRows) {
			return false, nil
		}

		return false, err
	}

	return true, nil
}

/*
 * UpsertUserBookWordChanges批量写入用户单词变更
 * @param userID 用户ID
 * @param changes 用户单词变更列表
 */
func (repo *PostgresRepository) UpsertUserBookWordChanges(userID int64, changes []BookWordChange) (int, error) {
	_ = userID
	_ = changes
	// 用户单词级变更暂时不启用，避免当前基础同步流程访问未启用的数据表
	return 0, ErrBookChangeInvalid
}
