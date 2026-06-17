package book

import "time"

// Book表示单词书表中的一条记录
type Book struct {
	ID          int64     // 单词书ID
	Title       string    // 单词书标题
	Description string    // 单词书描述
	Category    int16     // 单词书分类
	Language    string    // 单词书语言
	Version     int       // 单词书版本
	WordCount   int       // 单词数量
	Status      int16     // 单词书状态
	CreatedAt   time.Time // 创建时间
	UpdatedAt   time.Time // 最后更新时间
}

// BookWord表示单词书中的单词数据
type BookWord struct {
	WordID    int64  // 单词ID
	Word      string // 单词内容
	Phonetic  string // 单词音标
	Translate string // 单词翻译
}

// BookWordChange表示用户对单词书内单词的本地变更
type BookWordChange struct {
	BookID          int64  // 单词书ID
	WordID          int64  // 单词ID
	Operation       string // 变更操作
	Translate       string // 修改后的单词翻译
	ClientUpdatedAt string // 客户端本地修改时间
}
