-- local_meta 保存客户端本地数据库元信息。
-- 用于记录 schema 版本、内置词库导入状态等，不承载具体业务数据。
CREATE TABLE IF NOT EXISTS local_meta (
    key TEXT PRIMARY KEY, -- 元信息名称，例如 schema_version、seed_imported
    value TEXT NOT NULL, -- 元信息值
    updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP -- 更新时间
);

