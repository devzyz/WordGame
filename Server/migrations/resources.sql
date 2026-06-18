-- resources 保存服务端统一资源元信息。
-- 用户头像、音频、图片等文件本体保存在 storage.root 下，本表只保存路径、版本和校验信息。
CREATE TABLE IF NOT EXISTS resources (
    id BIGSERIAL PRIMARY KEY, -- 资源ID
    owner_user_id BIGINT NOT NULL DEFAULT 0, -- 资源归属用户ID，0表示系统资源
    resource_type VARCHAR(64) NOT NULL, -- 资源类型，例如icon、word_audio
    storage_scope VARCHAR(32) NOT NULL DEFAULT 'private', -- 存储访问范围
    storage_key TEXT NOT NULL UNIQUE, -- 资源相对存储路径
    original_name TEXT NOT NULL DEFAULT '', -- 原始文件名
    content_type VARCHAR(128) NOT NULL DEFAULT '', -- MIME类型
    extension VARCHAR(32) NOT NULL DEFAULT '', -- 文件扩展名
    size_bytes BIGINT NOT NULL DEFAULT 0, -- 文件大小
    sha256 VARCHAR(128) NOT NULL, -- 文件内容SHA256
    version INT NOT NULL DEFAULT 1, -- 同一用户同一资源类型的版本号
    status SMALLINT NOT NULL DEFAULT 1, -- 状态，1正常，2删除
    created_at TIMESTAMPTZ NOT NULL DEFAULT NOW(), -- 创建时间
    updated_at TIMESTAMPTZ NOT NULL DEFAULT NOW() -- 更新时间
);

CREATE INDEX IF NOT EXISTS idx_resources_owner_type
ON resources(owner_user_id, resource_type);

CREATE INDEX IF NOT EXISTS idx_resources_owner_type_version
ON resources(owner_user_id, resource_type, version DESC);

CREATE INDEX IF NOT EXISTS idx_resources_status
ON resources(status);

COMMENT ON TABLE resources IS '服务端统一资源元信息表';
COMMENT ON COLUMN resources.owner_user_id IS '资源归属用户ID，0表示系统资源';
COMMENT ON COLUMN resources.resource_type IS '资源类型，例如icon、word_audio';
COMMENT ON COLUMN resources.storage_key IS '资源相对存储路径';
COMMENT ON COLUMN resources.sha256 IS '文件内容SHA256';
COMMENT ON COLUMN resources.version IS '同一用户同一资源类型的版本号';
COMMENT ON COLUMN resources.status IS '状态，1正常，2删除';
