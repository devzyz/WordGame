package book

// BookResponse表示单词书元信息响应
type BookResponse struct {
	ID          int64  `json:"id"`          // 单词书ID
	Title       string `json:"title"`       // 单词书标题
	Description string `json:"description"` // 单词书描述
	Category    int16  `json:"category"`    // 单词书分类
	Language    string `json:"language"`    // 单词书语言
	Version     int    `json:"version"`     // 单词书版本
	WordCount   int    `json:"wordCount"`   // 单词数量
	Status      int16  `json:"status"`      // 单词书状态
}

// BookWordResponse表示单词书内的单词响应
type BookWordResponse struct {
	WordID    int64  `json:"wordId"`    // 单词ID
	Word      string `json:"word"`      // 单词内容
	Phonetic  string `json:"phonetic"`  // 单词音标
	Translate string `json:"translate"` // 单词翻译
}

/* --------------- 获取官方单词书列表 ---------------*/

// BookListRequest表示单词书列表请求
type BookListRequest struct {
	Limit  int `json:"limit"`  // 每页单词书数量
	Offset int `json:"offset"` // 跳过单词书数量
}

// BookListResponse表示单词书列表响应
type BookListResponse struct {
	Books  []BookResponse `json:"books"`  // 单词书列表
	Limit  int            `json:"limit"`  // 当前分页数量
	Offset int            `json:"offset"` // 当前分页偏移量
}

/* --------------- 获取当前用户已经绑定的单词书列表 ---------------*/

// UserBookListRequest表示当前用户词书同步列表请求
type UserBookListRequest struct {
	Limit  int `json:"limit"`  // 每页单词书数量
	Offset int `json:"offset"` // 跳过单词书数量
}

// UserBookListResponse表示当前用户词书同步列表响应
type UserBookListResponse struct {
	Books  []BookResponse `json:"books"`  // 当前用户已经绑定的词书列表
	Limit  int            `json:"limit"`  // 当前分页数量
	Offset int            `json:"offset"` // 当前分页偏移量
}

/* --------------- 获取单词书元信息 ---------------*/

// BookRequest表示单词书元信息请求
type BookRequest struct {
	BookID int64 `json:"bookId" binding:"required"` // 单词书ID
}

// 该接口响应复用公共BookResponse

/* --------------- 分页获取单词书内的单词 ---------------*/

// BookWordsRequest表示单词书单词分页请求
type BookWordsRequest struct {
	BookID int64 `json:"bookId" binding:"required"` // 单词书ID
	Limit  int   `json:"limit"`                     // 每页单词数量
	Offset int   `json:"offset"`                    // 跳过单词数量
}

// BookWordsPageResponse表示单词书分页单词响应
type BookWordsPageResponse struct {
	BookID  int64              `json:"bookId"`  // 单词书ID
	Version int                `json:"version"` // 单词书版本
	Total   int                `json:"total"`   // 单词总数
	Limit   int                `json:"limit"`   // 当前分页数量
	Offset  int                `json:"offset"`  // 当前分页偏移量
	Words   []BookWordResponse `json:"words"`   // 单词列表
}

/* --------------- 绑定当前用户与单词书 ---------------*/

// BindUserBookRequest表示绑定当前用户词书请求
type BindUserBookRequest struct {
	BookID  int64 `json:"bookId" binding:"required"` // 单词书ID
	Version int   `json:"version"`                   // 客户端已同步到本地的词书版本
}

// 该接口成功时返回空JSON对象

/* --------------- 解绑当前用户与单词书 ---------------*/

// UnbindUserBookRequest表示解绑当前用户词书请求
type UnbindUserBookRequest struct {
	BookID int64 `json:"bookId" binding:"required"` // 单词书ID
}

// 该接口成功时返回空JSON对象

/* --------------- 上传当前用户本地单词变更 ---------------*/

// UploadBookWordChangesRequest表示上传本地单词变更请求
type UploadBookWordChangesRequest struct {
	Changes []BookWordChangeRequest `json:"changes" binding:"required"` // 本地待上传的单词变更列表
}

// BookWordChangeRequest表示单条本地单词变更
type BookWordChangeRequest struct {
	BookID          int64  `json:"bookId" binding:"required"`    // 单词书ID
	WordID          int64  `json:"wordId" binding:"required"`    // 单词ID
	Operation       string `json:"operation" binding:"required"` // 变更操作，update_translate为修改翻译，delete_word为删除单词
	Translate       string `json:"translate"`                    // 修改后的单词翻译
	ClientUpdatedAt string `json:"clientUpdatedAt"`              // 客户端本地修改时间
}

// UploadBookWordChangesResponse表示上传本地单词变更响应
type UploadBookWordChangesResponse struct {
	Uploaded int `json:"uploaded"` // 成功处理的变更数量
}

/*
 * ToBookResponse转换单词书响应结构
 * @param b 单词书模型
 */
func ToBookResponse(b *Book) BookResponse {
	// 将数据库模型转换为接口响应模型
	return BookResponse{
		ID:          b.ID,
		Title:       b.Title,
		Description: b.Description,
		Category:    b.Category,
		Language:    b.Language,
		Version:     b.Version,
		WordCount:   b.WordCount,
		Status:      b.Status,
	}
}

/*
 * ToBookWordResponse转换单词响应结构
 * @param w 单词书单词模型
 */
func ToBookWordResponse(w BookWord) BookWordResponse {
	// 将单词关联模型转换为接口响应模型
	return BookWordResponse{
		WordID:    w.WordID,
		Word:      w.Word,
		Phonetic:  w.Phonetic,
		Translate: w.Translate,
	}
}
