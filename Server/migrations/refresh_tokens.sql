-- refresh_tokens 保存刷新令牌哈希。
-- 客户端访问 Book 接口需要 access token；access token 过期后通过 refresh token 续期。
CREATE TABLE IF NOT EXISTS refresh_tokens (
    id BIGSERIAL PRIMARY KEY, -- 刷新令牌记录ID
    user_id BIGINT NOT NULL REFERENCES users(id) ON DELETE CASCADE, -- 令牌归属用户ID
    token_hash TEXT NOT NULL UNIQUE, -- refresh token 哈希，不保存明文
    expires_at TIMESTAMPTZ NOT NULL, -- 过期时间
    revoked_at TIMESTAMPTZ, -- 吊销时间，为空表示未吊销
    created_at TIMESTAMPTZ NOT NULL DEFAULT NOW(), -- 创建时间
    updated_at TIMESTAMPTZ NOT NULL DEFAULT NOW() -- 更新时间
);

CREATE INDEX IF NOT EXISTS idx_refresh_tokens_user_id ON refresh_tokens(user_id);
CREATE INDEX IF NOT EXISTS idx_refresh_tokens_expires_at ON refresh_tokens(expires_at);

COMMENT ON TABLE refresh_tokens IS '刷新令牌表，只保存令牌哈希';
COMMENT ON COLUMN refresh_tokens.user_id IS '令牌归属用户ID';
COMMENT ON COLUMN refresh_tokens.token_hash IS 'refresh token 哈希，不保存明文';
COMMENT ON COLUMN refresh_tokens.expires_at IS '过期时间';
COMMENT ON COLUMN refresh_tokens.revoked_at IS '吊销时间，为空表示未吊销';
