-- books 保存客户端本地词书元信息。
-- 官方词书、系统内置词书和用户自定义词书共用该表。
CREATE TABLE IF NOT EXISTS books (
    id INTEGER PRIMARY KEY AUTOINCREMENT, -- 本地词书ID
    server_book_id INTEGER, -- 服务端 books.id，本地未上传词书可为空
    owner_user_id INTEGER NOT NULL DEFAULT 0, -- 词书归属用户，0表示官方或系统内置
    source_type INTEGER NOT NULL DEFAULT 2, -- 来源类型，1用户自定义，2官方
    title TEXT NOT NULL, -- 词书标题
    description TEXT NOT NULL DEFAULT '', -- 词书描述
    category INTEGER NOT NULL DEFAULT 0, -- 词书分类
    language TEXT NOT NULL DEFAULT 'en', -- 词书语言
    version INTEGER NOT NULL DEFAULT 1, -- 本地已同步的词书版本
    word_count INTEGER NOT NULL DEFAULT 0, -- 词书包含的单词数量
    status INTEGER NOT NULL DEFAULT 1, -- 状态，1启用，2停用或删除
    is_system INTEGER NOT NULL DEFAULT 0, -- 是否安装包内置系统词书，1是，0否
    allow_update INTEGER NOT NULL DEFAULT 1, -- 是否允许客户端更新
    allow_delete INTEGER NOT NULL DEFAULT 1, -- 是否允许客户端删除
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, -- 创建时间
    updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, -- 更新时间
    synced_at TEXT -- 最近同步时间
);

CREATE UNIQUE INDEX IF NOT EXISTS idx_books_owner_server_book_id
ON books(owner_user_id, server_book_id)
WHERE server_book_id IS NOT NULL;

CREATE INDEX IF NOT EXISTS idx_books_owner_source_status
ON books(owner_user_id, source_type, status);

CREATE INDEX IF NOT EXISTS idx_books_status
ON books(status);

