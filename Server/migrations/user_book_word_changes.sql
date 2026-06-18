-- user_book_word_changes 保存用户对官方词书内单词的个人覆盖。
-- 用户修改翻译或删除某个单词时写入该表，不直接修改官方 book_words，避免影响其他用户。
CREATE TABLE IF NOT EXISTS user_book_word_changes (
    id BIGSERIAL PRIMARY KEY, -- 用户单词变更记录ID
    user_id BIGINT NOT NULL REFERENCES users(id) ON DELETE CASCADE, -- 用户ID
    book_id BIGINT NOT NULL REFERENCES books(id) ON DELETE CASCADE, -- 官方词书ID
    word_id BIGINT NOT NULL REFERENCES words(id) ON DELETE RESTRICT, -- 单词ID
    translate TEXT, -- 用户覆盖后的翻译，删除状态下可为空
    status SMALLINT NOT NULL DEFAULT 1, -- 用户单词状态，1正常覆盖，2删除或隐藏
    client_updated_at TIMESTAMPTZ, -- 客户端本地修改时间
    created_at TIMESTAMPTZ NOT NULL DEFAULT NOW(), -- 创建时间
    updated_at TIMESTAMPTZ NOT NULL DEFAULT NOW(), -- 更新时间
    UNIQUE(user_id, book_id, word_id) -- 同一用户同一词书内的同一单词只保留一条覆盖记录
);

CREATE INDEX IF NOT EXISTS idx_user_book_word_changes_user_book
ON user_book_word_changes(user_id, book_id);

CREATE INDEX IF NOT EXISTS idx_user_book_word_changes_word_id
ON user_book_word_changes(word_id);

COMMENT ON TABLE user_book_word_changes IS '用户对官方词书内单词的个人覆盖表';
COMMENT ON COLUMN user_book_word_changes.user_id IS '用户ID';
COMMENT ON COLUMN user_book_word_changes.book_id IS '官方词书ID';
COMMENT ON COLUMN user_book_word_changes.word_id IS '单词ID';
COMMENT ON COLUMN user_book_word_changes.translate IS '用户覆盖后的翻译，删除状态下可为空';
COMMENT ON COLUMN user_book_word_changes.status IS '用户单词状态，1正常覆盖，2删除或隐藏';
COMMENT ON COLUMN user_book_word_changes.client_updated_at IS '客户端本地修改时间';
