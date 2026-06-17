package competition

// EventListRequest表示比赛列表请求
type EventListRequest struct {
	Mode   int `json:"mode"`   // 比赛模式，0表示全部
	Limit  int `json:"limit"`  // 每页比赛数量
	Offset int `json:"offset"` // 跳过比赛数量
}

// EventWordsRequest表示比赛单词请求
type EventWordsRequest struct {
	EventID int64 `json:"eventId" binding:"required"` // 比赛ID
}

// SubmitRecordRequest表示提交比赛成绩请求
type SubmitRecordRequest struct {
	EventID    int64                   `json:"eventId" binding:"required"` // 比赛ID
	DurationMs int                     `json:"durationMs"`                 // 本次比赛耗时毫秒数
	Answers    []CompetitionAnswerItem `json:"answers"`                    // 用户答题明细
}

// CompetitionAnswerItem表示单题答题请求
type CompetitionAnswerItem struct {
	WordID     int64  `json:"wordId" binding:"required"` // 单词ID
	UserAnswer string `json:"userAnswer"`                // 用户提交的答案
	CostMs     int    `json:"costMs"`                    // 单题耗时毫秒数
	SortOrder  int    `json:"sortOrder"`                 // 答题顺序
}

// RankingRequest表示比赛排行榜请求
type RankingRequest struct {
	EventID int64 `json:"eventId" binding:"required"` // 比赛ID
	Limit   int   `json:"limit"`                      // 每页记录数量
	Offset  int   `json:"offset"`                     // 跳过记录数量
}

// RatingRequest表示用户竞赛分请求
type RatingRequest struct {
}

// EventResponse表示比赛配置响应
type EventResponse struct {
	ID               int64  `json:"id"`               // 比赛ID
	Title            string `json:"title"`            // 比赛标题
	Mode             int16  `json:"mode"`             // 比赛模式，1为限时数量模式，2为定量耗时模式
	BookID           int64  `json:"bookId"`           // 比赛关联的单词书ID
	TimeLimitSeconds int    `json:"timeLimitSeconds"` // 限定时间秒数
	WordLimit        int    `json:"wordLimit"`        // 限定单词数量
	BaseRating       int    `json:"baseRating"`       // 本场比赛的基准竞赛分
	Status           int16  `json:"status"`           // 比赛状态
}

// EventListResponse表示比赛列表响应
type EventListResponse struct {
	Events []EventResponse `json:"events"` // 比赛列表
	Limit  int             `json:"limit"`  // 当前分页数量
	Offset int             `json:"offset"` // 当前分页偏移量
}

// EventWordResponse表示比赛单词响应
type EventWordResponse struct {
	WordID    int64  `json:"wordId"`    // 单词ID
	Word      string `json:"word"`      // 单词内容
	Phonetic  string `json:"phonetic"`  // 单词音标
	Translate string `json:"translate"` // 单词翻译
	SortOrder int    `json:"sortOrder"` // 单词顺序
}

// EventWordsResponse表示比赛单词列表响应
type EventWordsResponse struct {
	EventID int64               `json:"eventId"` // 比赛ID
	Words   []EventWordResponse `json:"words"`   // 比赛单词列表
}

// RecordResponse表示比赛成绩响应
type RecordResponse struct {
	ID           int64   `json:"id"`           // 比赛记录ID
	EventID      int64   `json:"eventId"`      // 比赛ID
	UserID       int64   `json:"userId"`       // 用户ID
	Username     string  `json:"username"`     // 用户名
	Mode         int16   `json:"mode"`         // 比赛模式
	TotalWords   int     `json:"totalWords"`   // 本次答题总数
	CorrectCount int     `json:"correctCount"` // 正确数量
	WrongCount   int     `json:"wrongCount"`   // 错误数量
	SkipCount    int     `json:"skipCount"`    // 跳过数量
	DurationMs   int     `json:"durationMs"`   // 本次耗时毫秒数
	Accuracy     float64 `json:"accuracy"`     // 正确率
	MatchScore   int     `json:"matchScore"`   // 本次比赛分数
	RankNo       int     `json:"rankNo"`       // 本场比赛排名
	RatingBefore int     `json:"ratingBefore"` // 赛前竞赛分
	RatingDelta  int     `json:"ratingDelta"`  // 本次竞赛分变化
	RatingAfter  int     `json:"ratingAfter"`  // 赛后竞赛分
}

// SubmitRecordResponse表示提交比赛成绩响应
type SubmitRecordResponse struct {
	Record RecordResponse `json:"record"` // 比赛成绩
	Rating RatingResponse `json:"rating"` // 当前竞赛分
}

// RankingResponse表示比赛排行榜响应
type RankingResponse struct {
	EventID int64            `json:"eventId"` // 比赛ID
	Records []RecordResponse `json:"records"` // 排行记录
	Limit   int              `json:"limit"`   // 当前分页数量
	Offset  int              `json:"offset"`  // 当前分页偏移量
}

// RatingResponse表示用户竞赛分响应
type RatingResponse struct {
	UserID       int64 `json:"userId"`       // 用户ID
	Rating       int   `json:"rating"`       // 当前竞赛分
	TotalMatches int   `json:"totalMatches"` // 总比赛次数
	WinCount     int   `json:"winCount"`     // 高排名次数
	BestRank     int   `json:"bestRank"`     // 历史最好排名
}

/*
 * ToEventResponse转换比赛配置响应
 * @param event 比赛配置模型
 */
func ToEventResponse(event CompetitionEvent) EventResponse {
	return EventResponse{
		ID:               event.ID,
		Title:            event.Title,
		Mode:             event.Mode,
		BookID:           event.BookID,
		TimeLimitSeconds: event.TimeLimitSeconds,
		WordLimit:        event.WordLimit,
		BaseRating:       event.BaseRating,
		Status:           event.Status,
	}
}

/*
 * ToEventWordResponse转换比赛单词响应
 * @param word 比赛单词模型
 */
func ToEventWordResponse(word CompetitionEventWord) EventWordResponse {
	return EventWordResponse{
		WordID:    word.WordID,
		Word:      word.Word,
		Phonetic:  word.Phonetic,
		Translate: word.Translate,
		SortOrder: word.SortOrder,
	}
}

/*
 * ToRecordResponse转换比赛成绩响应
 * @param record 比赛成绩模型
 */
func ToRecordResponse(record CompetitionRecord) RecordResponse {
	return RecordResponse{
		ID:           record.ID,
		EventID:      record.EventID,
		UserID:       record.UserID,
		Username:     record.Username,
		Mode:         record.Mode,
		TotalWords:   record.TotalWords,
		CorrectCount: record.CorrectCount,
		WrongCount:   record.WrongCount,
		SkipCount:    record.SkipCount,
		DurationMs:   record.DurationMs,
		Accuracy:     record.Accuracy,
		MatchScore:   record.MatchScore,
		RankNo:       record.RankNo,
		RatingBefore: record.RatingBefore,
		RatingDelta:  record.RatingDelta,
		RatingAfter:  record.RatingAfter,
	}
}

/*
 * ToRatingResponse转换用户竞赛分响应
 * @param rating 用户竞赛分模型
 */
func ToRatingResponse(rating UserCompetitionRating) RatingResponse {
	return RatingResponse{
		UserID:       rating.UserID,
		Rating:       rating.Rating,
		TotalMatches: rating.TotalMatches,
		WinCount:     rating.WinCount,
		BestRank:     rating.BestRank,
	}
}
