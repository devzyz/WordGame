-- users 保存用户账号基础信息。
-- Book 模块通过 users.id 识别当前登录用户；用户词书绑定、用户单词修改都归属到该 ID。
CREATE TABLE IF NOT EXISTS users (
    id BIGSERIAL PRIMARY KEY, -- 用户ID
    username VARCHAR(64) NOT NULL UNIQUE, -- 用户名，唯一
    password TEXT NOT NULL, -- 密码哈希
    status SMALLINT NOT NULL DEFAULT 1, -- 用户状态，1正常，2注销或停用
    icon_resource_id BIGINT NOT NULL DEFAULT 0, -- 头像资源ID，未设置时为0
    created_at TIMESTAMPTZ NOT NULL DEFAULT NOW(), -- 创建时间
    updated_at TIMESTAMPTZ NOT NULL DEFAULT NOW() -- 更新时间
);

COMMENT ON TABLE users IS '用户账号基础信息表';
COMMENT ON COLUMN users.id IS '用户ID';
COMMENT ON COLUMN users.username IS '用户名，唯一';
COMMENT ON COLUMN users.password IS '密码哈希';
COMMENT ON COLUMN users.status IS '用户状态，1正常，2注销或停用';
COMMENT ON COLUMN users.icon_resource_id IS '头像资源ID，未设置时为0';
