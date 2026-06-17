package competition

import "time"

// CompetitionEvent表示一场天梯赛配置
type CompetitionEvent struct {
	ID               int64  // 比赛ID
	Title            string // 比赛标题
	Mode             int16  // 比赛模式，1为限时数量模式，2为定量耗时模式
	BookID           int64  // 比赛关联的单词书ID
	TimeLimitSeconds int    // 限定时间秒数
	WordLimit        int    // 限定单词数量
	BaseRating       int    // 本场比赛的基准竞赛分
	Status           int16  // 比赛状态，1为启用
}

// CompetitionEventWord表示比赛单词快照
type CompetitionEventWord struct {
	ID        int64  // 快照记录ID
	EventID   int64  // 比赛ID
	WordID    int64  // 单词ID
	Word      string // 单词内容快照
	Phonetic  string // 音标快照
	Translate string // 翻译快照
	SortOrder int    // 单词顺序
}

// CompetitionRecord表示用户比赛记录
type CompetitionRecord struct {
	ID           int64     // 比赛记录ID
	EventID      int64     // 比赛ID
	UserID       int64     // 用户ID
	Username     string    // 用户名
	Mode         int16     // 比赛模式，冗余保存用于查询
	TotalWords   int       // 本次答题总数
	CorrectCount int       // 正确数量
	WrongCount   int       // 错误数量
	SkipCount    int       // 跳过数量
	DurationMs   int       // 本次耗时毫秒数
	Accuracy     float64   // 正确率
	MatchScore   int       // 本次比赛分数
	RankNo       int       // 本场比赛排名
	RatingBefore int       // 赛前竞赛分
	RatingDelta  int       // 本次竞赛分变化
	RatingAfter  int       // 赛后竞赛分
	Status       int16     // 记录状态，1为有效
	StartedAt    time.Time // 开始时间
	FinishedAt   time.Time // 完成时间
}

// CompetitionRecordWord表示用户单题答题明细
type CompetitionRecordWord struct {
	ID            int64  // 答题明细ID
	RecordID      int64  // 比赛记录ID
	EventID       int64  // 比赛ID
	UserID        int64  // 用户ID
	WordID        int64  // 单词ID
	Word          string // 单词内容快照
	CorrectAnswer string // 正确答案
	UserAnswer    string // 用户提交的答案
	IsCorrect     bool   // 是否回答正确
	CostMs        int    // 单题耗时毫秒数
	SortOrder     int    // 答题顺序
}

// UserCompetitionRating表示用户当前竞赛分
type UserCompetitionRating struct {
	UserID       int64 // 用户ID
	Rating       int   // 当前竞赛分
	TotalMatches int   // 总比赛次数
	WinCount     int   // 高排名次数
	BestRank     int   // 历史最好排名
}
