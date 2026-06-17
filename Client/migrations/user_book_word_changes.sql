-- user_book_word_changes 保存用户对官方词书内单词的个人覆盖。
-- 用户修改翻译或删除某个单词时写入该表，不直接修改官方 book_words，避免污染官方词书缓存。
CREATE TABLE IF NOT EXISTS user_book_word_changes (
    id INTEGER PRIMARY KEY AUTOINCREMENT, -- 本地用户单词变更记录ID
    user_id INTEGER NOT NULL, -- 服务端 users.id
    book_id INTEGER NOT NULL REFERENCES books(id) ON DELETE CASCADE, -- 本地官方词书ID
    server_book_id INTEGER NOT NULL, -- 服务端 books.id
    word_id INTEGER NOT NULL REFERENCES words(id) ON DELETE RESTRICT, -- 本地单词ID
    server_word_id INTEGER NOT NULL, -- 服务端 words.id
    translate TEXT, -- 用户覆盖后的翻译，删除状态下可为空
    status INTEGER NOT NULL DEFAULT 1, -- 用户单词状态，1正常覆盖，2删除或隐藏
    sync_status INTEGER NOT NULL DEFAULT 0, -- 上传状态，0待上传，1已同步，2上传失败
    client_updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, -- 客户端本地修改时间
    uploaded_at TEXT, -- 上传完成时间
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, -- 创建时间
    updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, -- 更新时间
    UNIQUE(user_id, book_id, word_id) -- 同一用户同一词书内的同一单词只保留一条覆盖记录
);

CREATE INDEX IF NOT EXISTS idx_user_book_word_changes_user_book
ON user_book_word_changes(user_id, book_id);

CREATE INDEX IF NOT EXISTS idx_user_book_word_changes_word_id
ON user_book_word_changes(word_id);

CREATE INDEX IF NOT EXISTS idx_user_book_word_changes_pending
ON user_book_word_changes(user_id, sync_status, id);

CREATE INDEX IF NOT EXISTS idx_user_book_word_changes_server_word
ON user_book_word_changes(server_book_id, server_word_id);

