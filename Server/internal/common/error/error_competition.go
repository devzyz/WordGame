package apperr

// 天梯赛模块错误码第二三位为03
const (
	CodeCompetitionEventNotFound ErrorCodes = 20301 // 比赛不存在
	CodeCompetitionRecordInvalid ErrorCodes = 20302 // 比赛记录无效
)

var (
	ErrCompetitionEventNotFound = NewAppError(CodeCompetitionEventNotFound)
	ErrCompetitionRecordInvalid = NewAppError(CodeCompetitionRecordInvalid)
)
