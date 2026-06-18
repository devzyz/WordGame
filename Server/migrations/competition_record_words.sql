-- competition_record_words 保存比赛单题答题明细。
-- 该表记录服务端判题结果，用于复盘、申诉和后续统计。
CREATE TABLE IF NOT EXISTS competition_record_words (
    id BIGSERIAL PRIMARY KEY, -- 答题明细ID
    record_id BIGINT NOT NULL REFERENCES competition_records(id) ON DELETE CASCADE, -- 比赛记录ID
    event_id BIGINT NOT NULL REFERENCES competition_events(id) ON DELETE CASCADE, -- 比赛ID
    user_id BIGINT NOT NULL REFERENCES users(id) ON DELETE CASCADE, -- 用户ID
    word_id BIGINT NOT NULL REFERENCES words(id) ON DELETE RESTRICT, -- 单词ID
    word VARCHAR(128) NOT NULL, -- 单词内容快照
    correct_answer TEXT NOT NULL DEFAULT '', -- 服务端判定的正确答案
    user_answer TEXT NOT NULL DEFAULT '', -- 用户提交答案
    is_correct BOOLEAN NOT NULL DEFAULT FALSE, -- 是否正确
    cost_ms INT NOT NULL DEFAULT 0, -- 单题耗时毫秒数
    sort_order INT NOT NULL DEFAULT 0, -- 答题顺序
    created_at TIMESTAMPTZ NOT NULL DEFAULT NOW(), -- 创建时间
    updated_at TIMESTAMPTZ NOT NULL DEFAULT NOW() -- 更新时间
);

CREATE INDEX IF NOT EXISTS idx_competition_record_words_record_id
ON competition_record_words(record_id);

CREATE INDEX IF NOT EXISTS idx_competition_record_words_event_user
ON competition_record_words(event_id, user_id);

CREATE INDEX IF NOT EXISTS idx_competition_record_words_word_id
ON competition_record_words(word_id);

COMMENT ON TABLE competition_record_words IS '天梯赛单题答题明细表';
COMMENT ON COLUMN competition_record_words.correct_answer IS '服务端判题使用的正确答案';
COMMENT ON COLUMN competition_record_words.user_answer IS '用户提交答案';
COMMENT ON COLUMN competition_record_words.is_correct IS '是否回答正确';
COMMENT ON COLUMN competition_record_words.cost_ms IS '单题耗时毫秒数';
