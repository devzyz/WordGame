-- user_word_books 保存用户拥有/同步了哪些官方词书。
-- 该表只记录用户与官方词书的绑定关系，不保存词书内容；词书内容仍来自 books、words、book_words。
CREATE TABLE IF NOT EXISTS user_word_books (
    id BIGSERIAL PRIMARY KEY, -- 用户词书绑定记录ID
    user_id BIGINT NOT NULL REFERENCES users(id) ON DELETE CASCADE, -- 用户ID
    book_id BIGINT NOT NULL REFERENCES books(id) ON DELETE CASCADE, -- 官方词书ID
    source_type SMALLINT NOT NULL DEFAULT 2, -- 来源类型，当前2表示官方词书
    last_synced_version INT NOT NULL DEFAULT 0, -- 客户端最近确认同步到本地的词书版本
    status SMALLINT NOT NULL DEFAULT 1, -- 绑定状态，1启用，2解绑
    created_at TIMESTAMPTZ NOT NULL DEFAULT NOW(), -- 创建时间
    updated_at TIMESTAMPTZ NOT NULL DEFAULT NOW(), -- 更新时间
    UNIQUE(user_id, book_id) -- 同一用户不能重复绑定同一本词书
);

CREATE INDEX IF NOT EXISTS idx_user_word_books_user_id ON user_word_books(user_id);
CREATE INDEX IF NOT EXISTS idx_user_word_books_book_id ON user_word_books(book_id);
CREATE INDEX IF NOT EXISTS idx_user_word_books_user_status ON user_word_books(user_id, status);

COMMENT ON TABLE user_word_books IS '用户官方词书绑定表';
COMMENT ON COLUMN user_word_books.user_id IS '用户ID';
COMMENT ON COLUMN user_word_books.book_id IS '官方词书ID';
COMMENT ON COLUMN user_word_books.source_type IS '来源类型，当前2表示官方词书';
COMMENT ON COLUMN user_word_books.last_synced_version IS '客户端最近确认同步到本地的词书版本';
COMMENT ON COLUMN user_word_books.status IS '绑定状态，1启用，2解绑';
