-- user_word_books 保存客户端本地用户拥有/同步了哪些官方词书。
-- 该表只记录用户与官方词书的绑定关系，不保存词书内容；词书内容仍来自 books、words、book_words。
CREATE TABLE IF NOT EXISTS user_word_books (
    id INTEGER PRIMARY KEY AUTOINCREMENT, -- 本地用户词书绑定记录ID
    user_id INTEGER NOT NULL, -- 服务端 users.id
    book_id INTEGER NOT NULL REFERENCES books(id) ON DELETE CASCADE, -- 本地官方词书ID
    server_book_id INTEGER NOT NULL, -- 服务端 books.id
    source_type INTEGER NOT NULL DEFAULT 2, -- 来源类型，当前2表示官方词书
    last_synced_version INTEGER NOT NULL DEFAULT 0, -- 本地最近确认同步到的词书版本
    status INTEGER NOT NULL DEFAULT 1, -- 绑定状态，1启用，2解绑
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, -- 创建时间
    updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, -- 更新时间
    UNIQUE(user_id, server_book_id) -- 同一用户不能重复绑定同一本服务端官方词书
);

CREATE INDEX IF NOT EXISTS idx_user_word_books_user_id
ON user_word_books(user_id);

CREATE INDEX IF NOT EXISTS idx_user_word_books_book_id
ON user_word_books(book_id);

CREATE INDEX IF NOT EXISTS idx_user_word_books_user_status
ON user_word_books(user_id, status);

