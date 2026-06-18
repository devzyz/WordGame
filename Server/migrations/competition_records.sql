-- competition_records 保存用户比赛成绩汇总。
-- 服务端提交成绩时会先插入记录，再在同一事务内回填排名和最终竞赛分变化。
CREATE TABLE IF NOT EXISTS competition_records (
    id BIGSERIAL PRIMARY KEY, -- 比赛记录ID
    event_id BIGINT NOT NULL REFERENCES competition_events(id) ON DELETE CASCADE, -- 比赛ID
    user_id BIGINT NOT NULL REFERENCES users(id) ON DELETE CASCADE, -- 用户ID
    mode SMALLINT NOT NULL, -- 比赛模式冗余，便于排行榜展示
    total_words INT NOT NULL DEFAULT 0, -- 本次答题总数
    correct_count INT NOT NULL DEFAULT 0, -- 正确数量
    wrong_count INT NOT NULL DEFAULT 0, -- 错误数量
    skip_count INT NOT NULL DEFAULT 0, -- 跳过数量
    duration_ms INT NOT NULL DEFAULT 0, -- 本次耗时毫秒数
    accuracy DOUBLE PRECISION NOT NULL DEFAULT 0, -- 正确率，0到1
    match_score INT NOT NULL DEFAULT 0, -- 本次比赛分数
    rank_no INT NOT NULL DEFAULT 0, -- 提交时计算出的本场排名
    rating_before INT NOT NULL DEFAULT 0, -- 赛前竞赛分
    rating_delta INT NOT NULL DEFAULT 0, -- 本次竞赛分变化
    rating_after INT NOT NULL DEFAULT 0, -- 赛后竞赛分
    status SMALLINT NOT NULL DEFAULT 1, -- 状态，1有效，2无效
    started_at TIMESTAMPTZ NOT NULL DEFAULT NOW(), -- 开始时间
    finished_at TIMESTAMPTZ NOT NULL DEFAULT NOW(), -- 完成时间
    created_at TIMESTAMPTZ NOT NULL DEFAULT NOW(), -- 创建时间
    updated_at TIMESTAMPTZ NOT NULL DEFAULT NOW() -- 更新时间
);

CREATE INDEX IF NOT EXISTS idx_competition_records_event_rank
ON competition_records(event_id, status, match_score DESC, accuracy DESC, duration_ms ASC, wrong_count ASC, id ASC);

CREATE INDEX IF NOT EXISTS idx_competition_records_user_id
ON competition_records(user_id);

CREATE INDEX IF NOT EXISTS idx_competition_records_event_user
ON competition_records(event_id, user_id);

COMMENT ON TABLE competition_records IS '天梯赛用户比赛成绩汇总表';
COMMENT ON COLUMN competition_records.match_score IS '服务端按答题明细重新计算的比赛分数';
COMMENT ON COLUMN competition_records.rank_no IS '提交时计算出的本场排名';
COMMENT ON COLUMN competition_records.rating_delta IS '本次竞赛分变化，包含排名加成';
COMMENT ON COLUMN competition_records.status IS '状态，1有效，2无效';
