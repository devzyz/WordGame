package competition

import (
	"errors"
	"math"
	"strings"
)

const (
	defaultPageLimit = 20   // 默认分页数量
	maxPageLimit     = 100  // 最大分页数量
	defaultRating    = 1000 // 默认竞赛分

	modeTimeLimited int16 = 1 // 限时数量模式
	modeWordLimited int16 = 2 // 定量耗时模式

	minRatingDelta = -50 // 单次最低竞赛分变化
	maxRatingDelta = 50  // 单次最高竞赛分变化
)

// 天梯赛模块业务错误
var (
	ErrCompetitionEventNotFound = errors.New("competition event not found")
	ErrCompetitionRecordInvalid = errors.New("competition record invalid")
)

// Service负责天梯赛模块业务逻辑
type Service struct {
	repo Repository // 天梯赛仓库
}

/*
 * NewService创建天梯赛业务服务
 * @param repo 天梯赛仓库
 */
func NewService(repo Repository) *Service {
	return &Service{repo: repo}
}

/*
 * GetEvents分页获取比赛配置列表
 * @param req 比赛列表请求
 */
func (s *Service) GetEvents(req EventListRequest) (*EventListResponse, error) {
	limit := normalizeLimit(req.Limit)
	offset := normalizeOffset(req.Offset)

	events, err := s.repo.FindEvents(req.Mode, limit, offset)
	if err != nil {
		return nil, err
	}

	eventResponses := make([]EventResponse, 0, len(events))
	for _, event := range events {
		eventResponses = append(eventResponses, ToEventResponse(event))
	}

	return &EventListResponse{
		Events: eventResponses,
		Limit:  limit,
		Offset: offset,
	}, nil
}

/*
 * GetEventWords获取比赛单词列表
 * @param req 比赛单词请求
 */
func (s *Service) GetEventWords(req EventWordsRequest) (*EventWordsResponse, error) {
	if req.EventID <= 0 {
		return nil, ErrCompetitionRecordInvalid
	}

	// 先校验比赛是否启用，避免返回已经停用或不存在的比赛单词
	event, err := s.repo.FindEventByID(req.EventID)
	if err != nil {
		return nil, err
	}

	words, err := s.repo.FindEventWords(req.EventID)
	if err != nil {
		return nil, err
	}
	if event.Mode == modeWordLimited && event.WordLimit > 0 && event.WordLimit < len(words) {
		// 定量耗时模式只下发本场比赛要求的单词数量
		words = words[:event.WordLimit]
	}

	wordResponses := make([]EventWordResponse, 0, len(words))
	for _, word := range words {
		wordResponses = append(wordResponses, ToEventWordResponse(word))
	}

	return &EventWordsResponse{
		EventID: req.EventID,
		Words:   wordResponses,
	}, nil
}

/*
 * SubmitRecord提交比赛成绩
 * @param userID 用户ID
 * @param req 提交比赛成绩请求
 */
func (s *Service) SubmitRecord(userID int64, req SubmitRecordRequest) (*SubmitRecordResponse, error) {
	if userID <= 0 || req.EventID <= 0 || req.DurationMs <= 0 {
		return nil, ErrCompetitionRecordInvalid
	}

	event, err := s.repo.FindEventByID(req.EventID)
	if err != nil {
		return nil, err
	}

	words, err := s.repo.FindEventWords(req.EventID)
	if err != nil {
		return nil, err
	}
	if len(words) == 0 {
		return nil, ErrCompetitionRecordInvalid
	}

	// 服务端根据比赛单词快照重新计算成绩，不信任客户端提交的正确率和分数
	record, recordWords, err := buildCompetitionRecord(userID, *event, words, req)
	if err != nil {
		return nil, err
	}

	// 基础竞赛分变化先按答题质量计算，最终排名加成在保存成绩时补充
	ratingDelta := calculateRatingDelta(record)
	savedRecord, rating, err := s.repo.SaveRecord(record, recordWords, ratingDelta)
	if err != nil {
		return nil, err
	}

	return &SubmitRecordResponse{
		Record: ToRecordResponse(*savedRecord),
		Rating: ToRatingResponse(*rating),
	}, nil
}

/*
 * GetRanking分页获取比赛排行榜
 * @param req 比赛排行榜请求
 */
func (s *Service) GetRanking(req RankingRequest) (*RankingResponse, error) {
	if req.EventID <= 0 {
		return nil, ErrCompetitionRecordInvalid
	}

	if _, err := s.repo.FindEventByID(req.EventID); err != nil {
		return nil, err
	}

	limit := normalizeLimit(req.Limit)
	offset := normalizeOffset(req.Offset)

	records, err := s.repo.FindRankings(req.EventID, limit, offset)
	if err != nil {
		return nil, err
	}

	recordResponses := make([]RecordResponse, 0, len(records))
	for _, record := range records {
		recordResponses = append(recordResponses, ToRecordResponse(record))
	}

	return &RankingResponse{
		EventID: req.EventID,
		Records: recordResponses,
		Limit:   limit,
		Offset:  offset,
	}, nil
}

/*
 * GetRating获取用户竞赛分
 * @param userID 用户ID
 */
func (s *Service) GetRating(userID int64) (*RatingResponse, error) {
	if userID <= 0 {
		return nil, ErrCompetitionRecordInvalid
	}

	rating, err := s.repo.FindUserRating(userID)
	if err != nil {
		return nil, err
	}

	return ptrRatingResponse(ToRatingResponse(*rating)), nil
}

/*
 * buildCompetitionRecord根据服务端单词快照构造比赛记录
 * @param userID 用户ID
 * @param event 比赛配置
 * @param words 比赛单词快照
 * @param req 提交比赛成绩请求
 */
func buildCompetitionRecord(userID int64, event CompetitionEvent, words []CompetitionEventWord, req SubmitRecordRequest) (*CompetitionRecord, []CompetitionRecordWord, error) {
	// 使用wordID映射比赛单词快照，保证判题依据来自服务器当前赛事配置
	wordMap := make(map[int64]CompetitionEventWord, len(words))
	for _, word := range words {
		wordMap[word.WordID] = word
	}

	expectedTotal := expectedTotalWords(event, len(words))
	if len(req.Answers) > expectedTotal {
		// 客户端提交题目数量超过赛事要求时直接拒绝，避免刷分
		return nil, nil, ErrCompetitionRecordInvalid
	}

	usedWordIDs := make(map[int64]struct{}, len(req.Answers))
	recordWords := make([]CompetitionRecordWord, 0, len(req.Answers))
	correctCount := 0
	wrongCount := 0
	skipCount := 0

	for index, answer := range req.Answers {
		word, ok := wordMap[answer.WordID]
		if !ok {
			return nil, nil, ErrCompetitionRecordInvalid
		}
		if _, exists := usedWordIDs[answer.WordID]; exists {
			// 同一个单词在一次比赛中只能提交一次
			return nil, nil, ErrCompetitionRecordInvalid
		}
		usedWordIDs[answer.WordID] = struct{}{}

		userAnswer := strings.TrimSpace(answer.UserAnswer)
		isCorrect := false
		if userAnswer == "" {
			skipCount++
		} else if isAnswerCorrect(userAnswer, answerCorrectText(event, word)) {
			isCorrect = true
			correctCount++
		} else {
			wrongCount++
		}

		sortOrder := answer.SortOrder
		if sortOrder <= 0 {
			sortOrder = index + 1
		}

		recordWords = append(recordWords, CompetitionRecordWord{
			EventID:       event.ID,
			UserID:        userID,
			WordID:        answer.WordID,
			Word:          word.Word,
			CorrectAnswer: answerCorrectText(event, word),
			UserAnswer:    userAnswer,
			IsCorrect:     isCorrect,
			CostMs:        maxInt(0, answer.CostMs),
			SortOrder:     sortOrder,
		})
	}

	totalWords := len(recordWords)
	if event.Mode == modeWordLimited && expectedTotal > totalWords {
		// 定量耗时模式必须按固定题量计分，未提交的单词按跳过处理
		skipCount += expectedTotal - totalWords
		totalWords = expectedTotal
	}
	if totalWords <= 0 && event.Mode != modeTimeLimited {
		return nil, nil, ErrCompetitionRecordInvalid
	}

	accuracy := 0.0
	if totalWords > 0 {
		accuracy = float64(correctCount) / float64(totalWords)
	}
	matchScore := calculateMatchScore(event, correctCount, wrongCount, skipCount, req.DurationMs, accuracy)

	return &CompetitionRecord{
		EventID:      event.ID,
		UserID:       userID,
		Mode:         event.Mode,
		TotalWords:   totalWords,
		CorrectCount: correctCount,
		WrongCount:   wrongCount,
		SkipCount:    skipCount,
		DurationMs:   req.DurationMs,
		Accuracy:     math.Round(accuracy*10000) / 10000,
		MatchScore:   matchScore,
		Status:       1,
	}, recordWords, nil
}

/*
 * calculateMatchScore计算本次比赛分数
 * @param event 比赛配置
 * @param correctCount 正确数量
 * @param wrongCount 错误数量
 * @param skipCount 跳过数量
 * @param durationMs 耗时毫秒数
 * @param accuracy 正确率
 */
func calculateMatchScore(event CompetitionEvent, correctCount int, wrongCount int, skipCount int, durationMs int, accuracy float64) int {
	// 基础分重视正确数量，同时对错误和跳过进行扣分
	score := correctCount*10 - wrongCount*5 - skipCount*2
	if event.Mode == modeTimeLimited {
		// 限时数量模式主要比较完成质量，正确率提供少量补充
		score += int(math.Round(accuracy * 10))
	}
	if event.Mode == modeWordLimited {
		referenceMs := event.TimeLimitSeconds * 1000
		if referenceMs <= 0 {
			// 定量耗时模式没有配置参考时间时，按每词六秒估算速度奖励基准
			referenceMs = expectedTotalWords(event, correctCount+wrongCount+skipCount) * 6000
		}
		if durationMs < referenceMs {
			score += (referenceMs - durationMs) / 1000
		}
	}

	return maxInt(0, score)
}

/*
 * calculateRatingDelta计算竞赛分基础变化
 * @param record 比赛记录
 */
func calculateRatingDelta(record *CompetitionRecord) int {
	delta := int(math.Round(float64(record.MatchScore)/10 + record.Accuracy*20))
	delta -= record.WrongCount * 2
	delta -= record.SkipCount
	if record.CorrectCount == 0 {
		delta = -20 - record.WrongCount*2 - record.SkipCount
	}

	return clampInt(delta, minRatingDelta, maxRatingDelta)
}

/*
 * answerCorrectText返回当前比赛模式下的正确答案
 * @param event 比赛配置
 * @param word 比赛单词快照
 */
func answerCorrectText(event CompetitionEvent, word CompetitionEventWord) string {
	if event.Mode == modeTimeLimited || event.Mode == modeWordLimited {
		// 天梯赛当前两种模式都复用单词拼写界面，答案是英文单词本身
		return word.Word
	}

	return word.Translate
}

/*
 * expectedTotalWords计算比赛要求的题目数量
 * @param event 比赛配置
 * @param wordCount 赛事单词数量
 */
func expectedTotalWords(event CompetitionEvent, wordCount int) int {
	if event.WordLimit > 0 && event.WordLimit < wordCount {
		return event.WordLimit
	}

	return wordCount
}

/*
 * isAnswerCorrect判断用户答案是否正确
 * @param userAnswer 用户答案
 * @param correctAnswer 正确答案
 */
func isAnswerCorrect(userAnswer string, correctAnswer string) bool {
	userNormalized := normalizeAnswer(userAnswer)
	if userNormalized == "" {
		return false
	}

	correctNormalized := normalizeAnswer(correctAnswer)
	if userNormalized == correctNormalized {
		return true
	}

	for _, part := range splitAnswerParts(correctAnswer) {
		if userNormalized == normalizeAnswer(part) {
			return true
		}
	}

	return false
}

/*
 * splitAnswerParts拆分多个正确答案
 * @param answer 正确答案
 */
func splitAnswerParts(answer string) []string {
	return strings.FieldsFunc(answer, func(r rune) bool {
		return r == '；' || r == ';' || r == '，' || r == ',' || r == '/' || r == '、' || r == '|' || r == '\n'
	})
}

/*
 * normalizeAnswer规范化答案文本
 * @param answer 答案文本
 */
func normalizeAnswer(answer string) string {
	return strings.ToLower(strings.TrimSpace(answer))
}

/*
 * normalizeLimit规范化分页数量
 * @param limit 每页数量
 */
func normalizeLimit(limit int) int {
	if limit <= 0 {
		return defaultPageLimit
	}
	if limit > maxPageLimit {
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
		return 0
	}

	return offset
}

/*
 * clampInt限制整数范围
 * @param value 原始数值
 * @param min 最小值
 * @param max 最大值
 */
func clampInt(value int, min int, max int) int {
	if value < min {
		return min
	}
	if value > max {
		return max
	}

	return value
}

/*
 * ptrRatingResponse返回竞赛分响应指针
 * @param response 竞赛分响应
 */
func ptrRatingResponse(response RatingResponse) *RatingResponse {
	return &response
}
