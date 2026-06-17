package book

import "errors"

const (
	defaultPageLimit = 1000 // 默认分页数量
	maxPageLimit     = 2000 // 最大分页数量
)

// 单词书模块业务错误
var (
	ErrBookNotFound      = errors.New("book not found")
	ErrBookChangeInvalid = errors.New("book change invalid")
)

// Service负责单词书模块业务逻辑
type Service struct {
	repo Repository // 单词书仓库
}

/*
 * NewService创建单词书业务服务
 * @param repo 单词书仓库
 */
func NewService(repo Repository) *Service {
	return &Service{repo: repo}
}

/*
 * GetBooks分页获取官方单词书列表
 * @param req 单词书列表请求
 */
func (s *Service) GetBooks(req BookListRequest) (*BookListResponse, error) {
	// 统一修正分页参数，防止客户端一次拉取过多单词书
	limit := normalizeLimit(req.Limit)
	offset := normalizeOffset(req.Offset)

	books, err := s.repo.FindBooks(limit, offset)
	if err != nil {
		return nil, err
	}

	// 将内部模型转换为接口响应模型
	bookResponses := make([]BookResponse, 0, len(books))
	for index := range books {
		bookResponses = append(bookResponses, ToBookResponse(&books[index]))
	}

	return &BookListResponse{
		Books:  bookResponses,
		Limit:  limit,
		Offset: offset,
	}, nil
}

/*
 * GetUserBooks分页获取当前用户已经绑定的单词书列表
 * @param userID 用户ID
 * @param req 当前用户词书同步列表请求
 */
func (s *Service) GetUserBooks(userID int64, req UserBookListRequest) (*UserBookListResponse, error) {
	// 统一修正分页参数，避免客户端一次拉取过多用户词书
	limit := normalizeLimit(req.Limit)
	offset := normalizeOffset(req.Offset)

	books, err := s.repo.FindUserBooks(userID, limit, offset)
	if err != nil {
		return nil, err
	}

	// 将用户已绑定的词书转换为接口响应模型
	bookResponses := make([]BookResponse, 0, len(books))
	for index := range books {
		bookResponses = append(bookResponses, ToBookResponse(&books[index]))
	}

	return &UserBookListResponse{
		Books:  bookResponses,
		Limit:  limit,
		Offset: offset,
	}, nil
}

/*
 * GetBook根据单词书ID获取单词书元信息
 * @param req 单词书元信息请求
 */
func (s *Service) GetBook(req BookRequest) (*Book, error) {
	// 元信息查询直接透传仓库结果
	return s.repo.FindBookByID(req.BookID)
}

/*
 * GetBookWords分页获取单词书内的单词
 * @param req 单词书单词分页请求
 */
func (s *Service) GetBookWords(req BookWordsRequest) (*BookWordsPageResponse, error) {
	// 先查询单词书元信息，确保单词书存在并拿到版本和总数
	book, err := s.repo.FindBookByID(req.BookID)
	if err != nil {
		return nil, err
	}

	// 统一修正分页参数，防止客户端传入过大或非法数值
	limit := normalizeLimit(req.Limit)
	offset := normalizeOffset(req.Offset)

	// 按分页参数查询当前页单词
	words, err := s.repo.FindBookWords(req.BookID, limit, offset)
	if err != nil {
		return nil, err
	}

	// 将内部模型转换为接口响应模型
	wordResponses := make([]BookWordResponse, 0, len(words))
	for _, word := range words {
		wordResponses = append(wordResponses, ToBookWordResponse(word))
	}

	// 返回分页数据和客户端继续拉取所需的元信息
	return &BookWordsPageResponse{
		BookID:  book.ID,
		Version: book.Version,
		Total:   book.WordCount,
		Limit:   limit,
		Offset:  offset,
		Words:   wordResponses,
	}, nil
}

/*
 * GetUserBookWords分页获取合并用户变更后的单词书单词
 * @param userID 用户ID
 * @param req 单词书单词分页请求
 */
func (s *Service) GetUserBookWords(userID int64, req BookWordsRequest) (*BookWordsPageResponse, error) {
	// 先查询单词书元信息，确保单词书存在并拿到版本和总数
	book, err := s.repo.FindBookByID(req.BookID)
	if err != nil {
		return nil, err
	}

	// 统一修正分页参数，防止客户端传入过大或非法数值
	limit := normalizeLimit(req.Limit)
	offset := normalizeOffset(req.Offset)

	// 查询时合并当前用户上传过的单词删除和翻译覆盖
	words, err := s.repo.FindUserBookWords(userID, req.BookID, limit, offset)
	if err != nil {
		return nil, err
	}

	// 将内部模型转换为接口响应模型
	wordResponses := make([]BookWordResponse, 0, len(words))
	for _, word := range words {
		wordResponses = append(wordResponses, ToBookWordResponse(word))
	}

	return &BookWordsPageResponse{
		BookID:  book.ID,
		Version: book.Version,
		Total:   book.WordCount,
		Limit:   limit,
		Offset:  offset,
		Words:   wordResponses,
	}, nil
}

/*
 * BindUserBook绑定当前用户和单词书
 * @param userID 用户ID
 * @param req 绑定当前用户词书请求
 */
func (s *Service) BindUserBook(userID int64, req BindUserBookRequest) error {
	// 先确认词书存在，避免用户绑定不存在或停用的词书
	book, err := s.repo.FindBookByID(req.BookID)
	if err != nil {
		return err
	}

	version := req.Version
	if version <= 0 || version > book.Version {
		// 客户端没有传版本或版本异常时使用服务端当前版本
		version = book.Version
	}

	return s.repo.UpsertUserBook(userID, req.BookID, version)
}

/*
 * UnbindUserBook解绑当前用户和单词书
 * @param userID 用户ID
 * @param req 解绑当前用户词书请求
 */
func (s *Service) UnbindUserBook(userID int64, req UnbindUserBookRequest) error {
	// 先确认词书存在，避免无效词书ID静默写入同步状态
	if _, err := s.repo.FindBookByID(req.BookID); err != nil {
		return err
	}

	return s.repo.DeleteUserBook(userID, req.BookID)
}

/*
 * UploadBookWordChanges上传当前用户本地单词变更
 * @param userID 用户ID
 * @param req 上传本地单词变更请求
 */
func (s *Service) UploadBookWordChanges(userID int64, req UploadBookWordChangesRequest) (*UploadBookWordChangesResponse, error) {
	_ = userID
	_ = req
	// 用户单词级变更暂时不启用，当前阶段只保留官方词书基础同步逻辑
	return nil, ErrBookChangeInvalid
}

/*
 * isSupportedChangeOperation判断本地单词变更操作是否支持
 * @param operation 变更操作
 */
func isSupportedChangeOperation(operation string) bool {
	return operation == "update_translate" || operation == "delete_word"
}

/*
 * normalizeLimit规范化分页数量
 * @param limit 每页数量
 */
func normalizeLimit(limit int) int {
	if limit <= 0 {
		// 未传或传入非正数时使用默认分页数量
		return defaultPageLimit
	}

	if limit > maxPageLimit {
		// 限制单次响应大小，避免一次拉取过多数据
		return maxPageLimit
	}

	return limit
}

/*
 * normalizeOffset规范化分页偏移量
 * @param offset 跳过数量
 */
func normalizeOffset(offset int) int {
	if offset < 0 {
		// 负数偏移没有意义，统一修正为起始位置
		return 0
	}

	return offset
}
