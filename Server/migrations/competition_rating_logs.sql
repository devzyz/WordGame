-- competition_rating_logs 保存每次比赛提交导致的竞赛分变化日志。
-- 该表用于审计和后续展示竞赛分变化历史。
CREATE TABLE IF NOT EXISTS competition_rating_logs (
    id BIGSERIAL PRIMARY KEY, -- 日志ID
    user_id BIGINT NOT NULL REFERENCES users(id) ON DELETE CASCADE, -- 用户ID
    event_id BIGINT NOT NULL REFERENCES competition_events(id) ON DELETE CASCADE, -- 比赛ID
    record_id BIGINT NOT NULL REFERENCES competition_records(id) ON DELETE CASCADE, -- 比赛记录ID
    rating_before INT NOT NULL DEFAULT 0, -- 变化前竞赛分
    rating_delta INT NOT NULL DEFAULT 0, -- 本次变化值
    rating_after INT NOT NULL DEFAULT 0, -- 变化后竞赛分
    reason TEXT NOT NULL DEFAULT '', -- 变化原因
    created_at TIMESTAMPTZ NOT NULL DEFAULT NOW() -- 创建时间
);

CREATE INDEX IF NOT EXISTS idx_competition_rating_logs_user_id
ON competition_rating_logs(user_id, id DESC);

CREATE INDEX IF NOT EXISTS idx_competition_rating_logs_event_id
ON competition_rating_logs(event_id);

CREATE INDEX IF NOT EXISTS idx_competition_rating_logs_record_id
ON competition_rating_logs(record_id);

COMMENT ON TABLE competition_rating_logs IS '天梯赛竞赛分变化日志表';
COMMENT ON COLUMN competition_rating_logs.rating_delta IS '本次竞赛分变化值';
COMMENT ON COLUMN competition_rating_logs.reason IS '竞赛分变化原因';
