-- books 保存词书元信息。
-- 官方公共词书和用户自定义词书共用该表：owner_user_id=0 表示官方词书，owner_user_id>0 表示用户自定义词书。
CREATE TABLE IF NOT EXISTS books (
    id BIGSERIAL PRIMARY KEY, -- 词书ID
    owner_user_id BIGINT NOT NULL DEFAULT 0, -- 词书归属用户，0表示官方公共词书
    source_type SMALLINT NOT NULL DEFAULT 2, -- 来源类型，1用户自定义，2官方
    title VARCHAR(128) NOT NULL, -- 词书标题
    description TEXT NOT NULL DEFAULT '', -- 词书描述
    category SMALLINT NOT NULL DEFAULT 0, -- 词书分类
    language VARCHAR(16) NOT NULL DEFAULT 'en', -- 词书语言
    version INT NOT NULL DEFAULT 1, -- 词书版本，官方词书更新时递增
    word_count INT NOT NULL DEFAULT 0, -- 词书包含的单词数量
    status SMALLINT NOT NULL DEFAULT 1, -- 状态，1启用，2停用或删除
    created_at TIMESTAMPTZ NOT NULL DEFAULT NOW(), -- 创建时间
    updated_at TIMESTAMPTZ NOT NULL DEFAULT NOW() -- 更新时间
);

CREATE INDEX IF NOT EXISTS idx_books_owner_source_status ON books(owner_user_id, source_type, status);
CREATE INDEX IF NOT EXISTS idx_books_status ON books(status);

COMMENT ON TABLE books IS '词书元信息表，官方词书和用户自定义词书共用';
COMMENT ON COLUMN books.owner_user_id IS '词书归属用户，0表示官方公共词书';
COMMENT ON COLUMN books.source_type IS '来源类型，1用户自定义，2官方';
COMMENT ON COLUMN books.version IS '词书版本，官方词书更新时递增';
COMMENT ON COLUMN books.word_count IS '词书包含的单词数量';
COMMENT ON COLUMN books.status IS '状态，1启用，2停用或删除';
