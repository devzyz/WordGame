package competition

import (
	"context"
	"errors"

	"github.com/jackc/pgx/v5"
	"github.com/jackc/pgx/v5/pgxpool"
)

// Repository定义天梯赛模块需要的数据访问能力
type Repository interface {
	// FindEvents分页查询比赛配置
	FindEvents(mode int, limit int, offset int) ([]CompetitionEvent, error)
	// FindEventByID根据比赛ID查询比赛配置
	FindEventByID(eventID int64) (*CompetitionEvent, error)
	// FindEventWords查询比赛单词
	FindEventWords(eventID int64) ([]CompetitionEventWord, error)
	// FindUserRating查询用户竞赛分
	FindUserRating(userID int64) (*UserCompetitionRating, error)
	// SaveRecord保存比赛成绩并更新竞赛分
	SaveRecord(record *CompetitionRecord, words []CompetitionRecordWord, ratingDelta int) (*CompetitionRecord, *UserCompetitionRating, error)
	// FindRankings分页查询比赛排行
	FindRankings(eventID int64, limit int, offset int) ([]CompetitionRecord, error)
}

// PostgresRepository表示PostgreSQL天梯赛仓库
type PostgresRepository struct {
	pool *pgxpool.Pool // PostgreSQL连接池
}

/*
 * NewPostgresRepository创建PostgreSQL天梯赛仓库
 * @param pool PostgreSQL连接池
 */
func NewPostgresRepository(pool *pgxpool.Pool) *PostgresRepository {
	return &PostgresRepository{pool: pool}
}

/*
 * FindEvents分页查询比赛配置
 * @param mode 比赛模式
 * @param limit 每页数量
 * @param offset 跳过数量
 */
func (repo *PostgresRepository) FindEvents(mode int, limit int, offset int) ([]CompetitionEvent, error) {
	query := `
		SELECT id, title, mode, book_id, time_limit_seconds, word_limit, base_rating, status
		FROM competition_events
		WHERE status = 1 AND ($1 = 0 OR mode = $1)
		ORDER BY id DESC
		LIMIT $2 OFFSET $3
	`

	rows, err := repo.pool.Query(context.Background(), query, mode, limit, offset)
	if err != nil {
		return nil, err
	}
	defer rows.Close()

	events := make([]CompetitionEvent, 0, limit)
	for rows.Next() {
		var event CompetitionEvent
		if err := rows.Scan(
			&event.ID,
			&event.Title,
			&event.Mode,
			&event.BookID,
			&event.TimeLimitSeconds,
			&event.WordLimit,
			&event.BaseRating,
			&event.Status,
		); err != nil {
			return nil, err
		}

		events = append(events, event)
	}

	if err := rows.Err(); err != nil {
		return nil, err
	}

	return events, nil
}

/*
 * FindEventByID根据比赛ID查询比赛配置
 * @param eventID 比赛ID
 */
func (repo *PostgresRepository) FindEventByID(eventID int64) (*CompetitionEvent, error) {
	const query = `
		SELECT id, title, mode, book_id, time_limit_seconds, word_limit, base_rating, status
		FROM competition_events
		WHERE id = $1 AND status = 1
	`

	event := &CompetitionEvent{}
	err := repo.pool.QueryRow(context.Background(), query, eventID).Scan(
		&event.ID,
		&event.Title,
		&event.Mode,
		&event.BookID,
		&event.TimeLimitSeconds,
		&event.WordLimit,
		&event.BaseRating,
		&event.Status,
	)
	if err != nil {
		if errors.Is(err, pgx.ErrNoRows) {
			return nil, ErrCompetitionEventNotFound
		}

		return nil, err
	}

	return event, nil
}

/*
 * FindEventWords查询比赛单词
 * @param eventID 比赛ID
 */
func (repo *PostgresRepository) FindEventWords(eventID int64) ([]CompetitionEventWord, error) {
	const query = `
		SELECT id, event_id, word_id, word, phonetic, translate, sort_order
		FROM competition_event_words
		WHERE event_id = $1
		ORDER BY sort_order, id
	`

	rows, err := repo.pool.Query(context.Background(), query, eventID)
	if err != nil {
		return nil, err
	}
	defer rows.Close()

	words := make([]CompetitionEventWord, 0)
	for rows.Next() {
		var word CompetitionEventWord
		if err := rows.Scan(
			&word.ID,
			&word.EventID,
			&word.WordID,
			&word.Word,
			&word.Phonetic,
			&word.Translate,
			&word.SortOrder,
		); err != nil {
			return nil, err
		}

		words = append(words, word)
	}

	if err := rows.Err(); err != nil {
		return nil, err
	}

	return words, nil
}

/*
 * FindUserRating查询用户竞赛分
 * @param userID 用户ID
 */
func (repo *PostgresRepository) FindUserRating(userID int64) (*UserCompetitionRating, error) {
	const query = `
		SELECT user_id, rating, total_matches, win_count, best_rank
		FROM user_competition_ratings
		WHERE user_id = $1
	`

	rating := &UserCompetitionRating{}
	err := repo.pool.QueryRow(context.Background(), query, userID).Scan(
		&rating.UserID,
		&rating.Rating,
		&rating.TotalMatches,
		&rating.WinCount,
		&rating.BestRank,
	)
	if err != nil {
		if errors.Is(err, pgx.ErrNoRows) {
			return &UserCompetitionRating{UserID: userID, Rating: defaultRating}, nil
		}

		return nil, err
	}

	return rating, nil
}

/*
 * SaveRecord保存比赛成绩并更新竞赛分
 * @param record 比赛成绩
 * @param words 答题明细
 * @param ratingDelta 基础竞赛分变化
 */
func (repo *PostgresRepository) SaveRecord(record *CompetitionRecord, words []CompetitionRecordWord, ratingDelta int) (*CompetitionRecord, *UserCompetitionRating, error) {
	ctx := context.Background()
	// 成绩明细，排名，竞赛分和积分日志必须同时成功或同时回滚
	tx, err := repo.pool.Begin(ctx)
	if err != nil {
		return nil, nil, err
	}
	defer tx.Rollback(ctx)

	rating, err := ensureUserRating(ctx, tx, record.UserID)
	if err != nil {
		return nil, nil, err
	}

	// 锁定当前用户竞赛分，避免同一用户并发提交时出现积分覆盖
	record.RatingBefore = rating.Rating
	record.RatingDelta = ratingDelta
	record.RatingAfter = maxInt(0, record.RatingBefore+ratingDelta)

	const insertRecord = `
		INSERT INTO competition_records (
			event_id, user_id, mode, total_words, correct_count, wrong_count, skip_count,
			duration_ms, accuracy, match_score, rank_no, rating_before, rating_delta,
			rating_after, status, started_at, finished_at
		)
		VALUES ($1, $2, $3, $4, $5, $6, $7, $8, $9, $10, 0, $11, $12, $13, 1, NOW(), NOW())
		RETURNING id, started_at, finished_at
	`

	if err := tx.QueryRow(
		ctx,
		insertRecord,
		record.EventID,
		record.UserID,
		record.Mode,
		record.TotalWords,
		record.CorrectCount,
		record.WrongCount,
		record.SkipCount,
		record.DurationMs,
		record.Accuracy,
		record.MatchScore,
		record.RatingBefore,
		record.RatingDelta,
		record.RatingAfter,
	).Scan(&record.ID, &record.StartedAt, &record.FinishedAt); err != nil {
		return nil, nil, err
	}

	// 保存每一题的服务端判题结果，后续可以用于复盘和申诉
	for _, word := range words {
		const insertWord = `
			INSERT INTO competition_record_words (
				record_id, event_id, user_id, word_id, word, correct_answer, user_answer,
				is_correct, cost_ms, sort_order
			)
			VALUES ($1, $2, $3, $4, $5, $6, $7, $8, $9, $10)
		`
		if _, err := tx.Exec(
			ctx,
			insertWord,
			record.ID,
			word.EventID,
			word.UserID,
			word.WordID,
			word.Word,
			word.CorrectAnswer,
			word.UserAnswer,
			word.IsCorrect,
			word.CostMs,
			word.SortOrder,
		); err != nil {
			return nil, nil, err
		}
	}

	rankNo, err := calculateRankNo(ctx, tx, record)
	if err != nil {
		return nil, nil, err
	}
	record.RankNo = rankNo

	// 排名保存后才能计算排名加成，因此在事务内修正最终竞赛分
	record.RatingDelta = clampInt(ratingDelta+calculateRankRatingBonus(record.RankNo), minRatingDelta, maxRatingDelta)
	record.RatingAfter = maxInt(0, record.RatingBefore+record.RatingDelta)

	const updateRecord = `
		UPDATE competition_records
		SET rank_no = $1,
		    rating_delta = $2,
		    rating_after = $3,
		    updated_at = NOW()
		WHERE id = $4
	`
	if _, err := tx.Exec(ctx, updateRecord, record.RankNo, record.RatingDelta, record.RatingAfter, record.ID); err != nil {
		return nil, nil, err
	}

	rating.Rating = record.RatingAfter
	rating.TotalMatches++
	if record.RankNo > 0 && record.RankNo <= 10 {
		rating.WinCount++
	}
	if rating.BestRank == 0 || (record.RankNo > 0 && record.RankNo < rating.BestRank) {
		rating.BestRank = record.RankNo
	}

	const updateRating = `
		UPDATE user_competition_ratings
		SET rating = $1, total_matches = $2, win_count = $3, best_rank = $4, updated_at = NOW()
		WHERE user_id = $5
	`
	if _, err := tx.Exec(ctx, updateRating, rating.Rating, rating.TotalMatches, rating.WinCount, rating.BestRank, record.UserID); err != nil {
		return nil, nil, err
	}

	const insertLog = `
		INSERT INTO competition_rating_logs (user_id, event_id, record_id, rating_before, rating_delta, rating_after, reason)
		VALUES ($1, $2, $3, $4, $5, $6, $7)
	`
	if _, err := tx.Exec(ctx, insertLog, record.UserID, record.EventID, record.ID, record.RatingBefore, record.RatingDelta, record.RatingAfter, "competition submit"); err != nil {
		return nil, nil, err
	}

	if err := tx.Commit(ctx); err != nil {
		return nil, nil, err
	}

	return record, rating, nil
}

/*
 * FindRankings分页查询比赛排行
 * @param eventID 比赛ID
 * @param limit 每页数量
 * @param offset 跳过数量
 */
func (repo *PostgresRepository) FindRankings(eventID int64, limit int, offset int) ([]CompetitionRecord, error) {
	// 排行榜按实时成绩重新计算展示排名，避免旧记录中保存的排名影响当前展示
	const query = `
		WITH ranked_records AS (
			SELECT cr.id, cr.event_id, cr.user_id, COALESCE(u.username, '') AS username, cr.mode,
			       cr.total_words, cr.correct_count, cr.wrong_count, cr.skip_count,
			       cr.duration_ms, cr.accuracy, cr.match_score,
			       ROW_NUMBER() OVER (
			           ORDER BY cr.match_score DESC, cr.accuracy DESC, cr.duration_ms ASC, cr.wrong_count ASC, cr.id ASC
			       ) AS display_rank,
			       cr.rating_before, cr.rating_delta, cr.rating_after, cr.status,
			       cr.started_at, cr.finished_at
			FROM competition_records cr
			LEFT JOIN users u ON u.id = cr.user_id
			WHERE cr.event_id = $1 AND cr.status = 1
		)
		SELECT id, event_id, user_id, username, mode,
		       total_words, correct_count, wrong_count, skip_count,
		       duration_ms, accuracy, match_score, display_rank,
		       rating_before, rating_delta, rating_after, status,
		       started_at, finished_at
		FROM ranked_records
		ORDER BY display_rank
		LIMIT $2 OFFSET $3
	`

	rows, err := repo.pool.Query(context.Background(), query, eventID, limit, offset)
	if err != nil {
		return nil, err
	}
	defer rows.Close()

	records := make([]CompetitionRecord, 0, limit)
	for rows.Next() {
		var record CompetitionRecord
		if err := rows.Scan(
			&record.ID,
			&record.EventID,
			&record.UserID,
			&record.Username,
			&record.Mode,
			&record.TotalWords,
			&record.CorrectCount,
			&record.WrongCount,
			&record.SkipCount,
			&record.DurationMs,
			&record.Accuracy,
			&record.MatchScore,
			&record.RankNo,
			&record.RatingBefore,
			&record.RatingDelta,
			&record.RatingAfter,
			&record.Status,
			&record.StartedAt,
			&record.FinishedAt,
		); err != nil {
			return nil, err
		}

		records = append(records, record)
	}

	if err := rows.Err(); err != nil {
		return nil, err
	}

	return records, nil
}

/*
 * ensureUserRating确保用户竞赛分记录存在
 * @param ctx 请求上下文
 * @param tx 数据库事务
 * @param userID 用户ID
 */
func ensureUserRating(ctx context.Context, tx pgx.Tx, userID int64) (*UserCompetitionRating, error) {
	const insertRating = `
		INSERT INTO user_competition_ratings (user_id, rating, total_matches, win_count, best_rank)
		VALUES ($1, $2, 0, 0, 0)
		ON CONFLICT (user_id) DO NOTHING
	`
	if _, err := tx.Exec(ctx, insertRating, userID, defaultRating); err != nil {
		return nil, err
	}

	// FORUPDATE用于锁住用户积分行，配合事务保证积分更新一致
	const selectRating = `
		SELECT user_id, rating, total_matches, win_count, best_rank
		FROM user_competition_ratings
		WHERE user_id = $1
		FOR UPDATE
	`
	rating := &UserCompetitionRating{}
	if err := tx.QueryRow(ctx, selectRating, userID).Scan(
		&rating.UserID,
		&rating.Rating,
		&rating.TotalMatches,
		&rating.WinCount,
		&rating.BestRank,
	); err != nil {
		return nil, err
	}

	return rating, nil
}

/*
 * calculateRankNo计算当前成绩排名
 * @param ctx 请求上下文
 * @param tx 数据库事务
 * @param record 比赛成绩
 */
func calculateRankNo(ctx context.Context, tx pgx.Tx, record *CompetitionRecord) (int, error) {
	const query = `
		SELECT COUNT(*) + 1
		FROM competition_records
		WHERE event_id = $1 AND status = 1 AND (
			match_score > $2
			OR (match_score = $2 AND accuracy > $3)
			OR (match_score = $2 AND accuracy = $3 AND duration_ms < $4)
			OR (match_score = $2 AND accuracy = $3 AND duration_ms = $4 AND wrong_count < $5)
			OR (match_score = $2 AND accuracy = $3 AND duration_ms = $4 AND wrong_count = $5 AND id < $6)
		)
	`

	var rankNo int
	if err := tx.QueryRow(ctx, query, record.EventID, record.MatchScore, record.Accuracy, record.DurationMs, record.WrongCount, record.ID).Scan(&rankNo); err != nil {
		return 0, err
	}

	return rankNo, nil
}

/*
 * calculateRankRatingBonus计算排名对应的竞赛分加成
 * @param rankNo 当前比赛排名
 */
func calculateRankRatingBonus(rankNo int) int {
	if rankNo <= 0 {
		return 0
	}
	if rankNo == 1 {
		return 20
	}
	if rankNo <= 3 {
		return 15
	}
	if rankNo <= 10 {
		return 8
	}
	if rankNo <= 50 {
		return 2
	}

	return -2
}

/*
 * maxInt返回两个整数中的较大值
 * @param a 整数
 * @param b 整数
 */
func maxInt(a int, b int) int {
	if a > b {
		return a
	}

	return b
}
