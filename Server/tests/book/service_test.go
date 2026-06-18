package book_test

import (
	"errors"
	"testing"

	bookpkg "wordgame/internal/book"
)

/*
 * TestServiceGetBookWordsDefaultPagination验证默认分页参数
 * @param t 测试上下文
 */
func TestServiceGetBookWordsDefaultPagination(t *testing.T) {
	repo := newFakeRepository()
	service := bookpkg.NewService(repo)

	resp, err := service.GetBookWords(bookpkg.BookWordsRequest{
		BookID: 1,
		Limit:  0,
		Offset: -1,
	})
	if err != nil {
		t.Fatalf("GetBookWords() error = %v", err)
	}

	if repo.lastLimit != 1000 {
		t.Fatalf("limit = %d, want %d", repo.lastLimit, 1000)
	}
	if repo.lastOffset != 0 {
		t.Fatalf("offset = %d, want %d", repo.lastOffset, 0)
	}
	if resp.Total != repo.book.WordCount {
		t.Fatalf("total = %d, want %d", resp.Total, repo.book.WordCount)
	}
}

/*
 * TestServiceGetBookWordsMaxLimit验证分页数量上限
 * @param t 测试上下文
 */
func TestServiceGetBookWordsMaxLimit(t *testing.T) {
	repo := newFakeRepository()
	service := bookpkg.NewService(repo)

	_, err := service.GetBookWords(bookpkg.BookWordsRequest{
		BookID: 1,
		Limit:  9999,
		Offset: 10,
	})
	if err != nil {
		t.Fatalf("GetBookWords() error = %v", err)
	}

	if repo.lastLimit != 2000 {
		t.Fatalf("limit = %d, want %d", repo.lastLimit, 2000)
	}
	if repo.lastOffset != 10 {
		t.Fatalf("offset = %d, want %d", repo.lastOffset, 10)
	}
}

/*
 * TestServiceGetBookNotFound验证单词书不存在错误
 * @param t 测试上下文
 */
func TestServiceGetBookNotFound(t *testing.T) {
	repo := newFakeRepository()
	service := bookpkg.NewService(repo)

	_, err := service.GetBook(bookpkg.BookRequest{BookID: 2})
	if !errors.Is(err, bookpkg.ErrBookNotFound) {
		t.Fatalf("GetBook() error = %v, want %v", err, bookpkg.ErrBookNotFound)
	}
}

type fakeRepository struct {
	book       *bookpkg.Book      // 测试单词书数据
	words      []bookpkg.BookWord // 测试单词数据
	lastBookID int64              // 最近一次查询的单词书ID
	lastLimit  int                // 最近一次查询的分页数量
	lastOffset int                // 最近一次查询的分页偏移量
}

/*
 * newFakeRepository创建测试单词书仓库
 */
func newFakeRepository() *fakeRepository {
	return &fakeRepository{
		book: &bookpkg.Book{
			ID:        1,
			Title:     "CET4",
			Version:   1,
			WordCount: 50000,
			Status:    1,
		},
		words: []bookpkg.BookWord{
			{
				WordID:    1,
				Word:      "apple",
				Phonetic:  "apple",
				Translate: "苹果",
			},
		},
	}
}

/*
 * FindBooks分页查询测试单词书列表
 * @param limit 每页数量
 * @param offset 跳过数量
 */
func (repo *fakeRepository) FindBooks(limit int, offset int) ([]bookpkg.Book, error) {
	if repo.book == nil {
		return []bookpkg.Book{}, nil
	}

	return []bookpkg.Book{*repo.book}, nil
}

/*
 * FindUserBooks分页查询测试用户词书列表
 * @param userID 用户ID
 * @param limit 每页数量
 * @param offset 跳过数量
 */
func (repo *fakeRepository) FindUserBooks(userID int64, limit int, offset int) ([]bookpkg.Book, error) {
	if repo.book == nil || userID <= 0 {
		return []bookpkg.Book{}, nil
	}

	return []bookpkg.Book{*repo.book}, nil
}

/*
 * FindBookByID根据单词书ID查询测试单词书
 * @param bookID 单词书ID
 */
func (repo *fakeRepository) FindBookByID(bookID int64) (*bookpkg.Book, error) {
	if repo.book == nil || repo.book.ID != bookID {
		return nil, bookpkg.ErrBookNotFound
	}

	return repo.book, nil
}

/*
 * FindBookWords分页查询测试单词数据
 * @param bookID 单词书ID
 * @param limit 每页数量
 * @param offset 跳过数量
 */
func (repo *fakeRepository) FindBookWords(bookID int64, limit int, offset int) ([]bookpkg.BookWord, error) {
	repo.lastBookID = bookID
	repo.lastLimit = limit
	repo.lastOffset = offset

	return repo.words, nil
}

/*
 * FindUserBookWords分页查询测试用户单词数据
 * @param userID 用户ID
 * @param bookID 单词书ID
 * @param limit 每页数量
 * @param offset 跳过数量
 */
func (repo *fakeRepository) FindUserBookWords(userID int64, bookID int64, limit int, offset int) ([]bookpkg.BookWord, error) {
	return repo.FindBookWords(bookID, limit, offset)
}

/*
 * UpsertUserBook绑定测试用户词书
 * @param userID 用户ID
 * @param bookID 单词书ID
 * @param version 客户端已同步到本地的词书版本
 */
func (repo *fakeRepository) UpsertUserBook(userID int64, bookID int64, version int) error {
	if repo.book == nil || repo.book.ID != bookID {
		return bookpkg.ErrBookNotFound
	}

	return nil
}

/*
 * DeleteUserBook删除测试用户词书绑定
 * @param userID 用户ID
 * @param bookID 单词书ID
 */
func (repo *fakeRepository) DeleteUserBook(userID int64, bookID int64) error {
	if repo.book == nil || repo.book.ID != bookID {
		return bookpkg.ErrBookNotFound
	}

	return nil
}

/*
 * UserBookExists判断测试用户是否已绑定单词书
 * @param userID 用户ID
 * @param bookID 单词书ID
 */
func (repo *fakeRepository) UserBookExists(userID int64, bookID int64) (bool, error) {
	return repo.book != nil && repo.book.ID == bookID && userID > 0, nil
}

/*
 * UpsertUserBookWordChanges批量写入测试用户单词变更
 * @param userID 用户ID
 * @param changes 用户单词变更列表
 */
func (repo *fakeRepository) UpsertUserBookWordChanges(userID int64, changes []bookpkg.BookWordChange) (int, error) {
	return len(changes), nil
}
