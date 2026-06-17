-- competition_records 保存客户端本地缓存的比赛成绩汇总。
-- 该表用于离线展示最近提交结果和排行榜回包缓存，不作为服务端判题依据。
CREATE TABLE IF NOT EXISTS competition_records (
    id INTEGER PRIMARY KEY AUTOINCREMENT, -- 本地比赛记录ID
    server_record_id INTEGER, -- 服务端比赛记录ID
    server_event_id INTEGER NOT NULL, -- 服务端比赛ID
    user_id INTEGER NOT NULL, -- 服务端用户ID
    mode INTEGER NOT NULL, -- 比赛模式
    total_words INTEGER NOT NULL DEFAULT 0, -- 本次答题总数
    correct_count INTEGER NOT NULL DEFAULT 0, -- 正确数量
    wrong_count INTEGER NOT NULL DEFAULT 0, -- 错误数量
    skip_count INTEGER NOT NULL DEFAULT 0, -- 跳过数量
    duration_ms INTEGER NOT NULL DEFAULT 0, -- 本次耗时毫秒数
    accuracy REAL NOT NULL DEFAULT 0, -- 正确率，0到1
    match_score INTEGER NOT NULL DEFAULT 0, -- 本次比赛分数
    rank_no INTEGER NOT NULL DEFAULT 0, -- 本场比赛排名
    rating_before INTEGER NOT NULL DEFAULT 0, -- 赛前竞赛分
    rating_delta INTEGER NOT NULL DEFAULT 0, -- 本次竞赛分变化
    rating_after INTEGER NOT NULL DEFAULT 0, -- 赛后竞赛分
    status INTEGER NOT NULL DEFAULT 1, -- 状态，1有效，2无效
    started_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, -- 开始时间
    finished_at TEXT, -- 结束时间
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, -- 创建时间
    updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP -- 更新时间
);

CREATE INDEX IF NOT EXISTS idx_local_competition_records_event_rank
ON competition_records(server_event_id, rank_no);

CREATE INDEX IF NOT EXISTS idx_local_competition_records_user_id
ON competition_records(user_id);

CREATE INDEX IF NOT EXISTS idx_local_competition_records_server_record_id
ON competition_records(server_record_id);
