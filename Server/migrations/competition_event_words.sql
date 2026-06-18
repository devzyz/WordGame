-- competition_event_words 保存比赛单词快照。
-- 比赛下发和判题都使用该快照，避免词书后续更新影响已经配置好的比赛。
CREATE TABLE IF NOT EXISTS competition_event_words (
    id BIGSERIAL PRIMARY KEY, -- 比赛单词快照ID
    event_id BIGINT NOT NULL REFERENCES competition_events(id) ON DELETE CASCADE, -- 比赛ID
    word_id BIGINT NOT NULL REFERENCES words(id) ON DELETE RESTRICT, -- 原始单词ID
    word VARCHAR(128) NOT NULL, -- 单词内容快照
    phonetic VARCHAR(128) NOT NULL DEFAULT '', -- 音标快照
    translate TEXT NOT NULL DEFAULT '', -- 翻译快照
    sort_order INT NOT NULL DEFAULT 0, -- 比赛内单词顺序
    created_at TIMESTAMPTZ NOT NULL DEFAULT NOW(), -- 创建时间
    updated_at TIMESTAMPTZ NOT NULL DEFAULT NOW(), -- 更新时间
    UNIQUE(event_id, word_id)
);

CREATE INDEX IF NOT EXISTS idx_competition_event_words_event_order
ON competition_event_words(event_id, sort_order, id);

CREATE INDEX IF NOT EXISTS idx_competition_event_words_word_id
ON competition_event_words(word_id);

COMMENT ON TABLE competition_event_words IS '天梯赛比赛单词快照表';
COMMENT ON COLUMN competition_event_words.event_id IS '比赛ID';
COMMENT ON COLUMN competition_event_words.word_id IS '原始单词ID';
COMMENT ON COLUMN competition_event_words.word IS '比赛配置时的单词内容快照';
COMMENT ON COLUMN competition_event_words.translate IS '比赛配置时的翻译快照';
COMMENT ON COLUMN competition_event_words.sort_order IS '比赛内单词顺序';
