-- local_user_sync_state 保存客户端本地每个用户的同步游标。
-- 用于记录最近一次用户词书同步和本地变更上传时间，不保存具体词书内容。
CREATE TABLE IF NOT EXISTS local_user_sync_state (
    user_id INTEGER PRIMARY KEY, -- 服务端 users.id
    last_book_sync_at TEXT, -- 最近一次用户词书同步时间
    last_upload_sync_at TEXT, -- 最近一次本地变更上传时间
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, -- 创建时间
    updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP -- 更新时间
);

