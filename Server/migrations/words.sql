-- words 保存单词基础信息。
-- 该表不表达单词属于哪本书；词书归属关系由 book_words 表维护。
CREATE TABLE IF NOT EXISTS words (
    id BIGSERIAL PRIMARY KEY, -- 单词ID
    word VARCHAR(128) NOT NULL UNIQUE, -- 单词文本，唯一
    phonetic VARCHAR(128) NOT NULL DEFAULT '', -- 音标
    audio TEXT NOT NULL DEFAULT '', -- 音频地址或音频资源标识
    created_at TIMESTAMPTZ NOT NULL DEFAULT NOW(), -- 创建时间
    updated_at TIMESTAMPTZ NOT NULL DEFAULT NOW() -- 更新时间
);

COMMENT ON TABLE words IS '单词基础信息表';
COMMENT ON COLUMN words.word IS '单词文本，唯一';
COMMENT ON COLUMN words.phonetic IS '音标';
COMMENT ON COLUMN words.audio IS '音频地址或音频资源标识';
