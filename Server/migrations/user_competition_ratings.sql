-- user_competition_ratings 保存用户当前竞赛分聚合状态。
-- SaveRecord 会在同一事务内锁定该表行并更新竞赛分，避免并发提交覆盖。
CREATE TABLE IF NOT EXISTS user_competition_ratings (
    user_id BIGINT PRIMARY KEY REFERENCES users(id) ON DELETE CASCADE, -- 用户ID
    rating INT NOT NULL DEFAULT 1000, -- 当前竞赛分
    total_matches INT NOT NULL DEFAULT 0, -- 总比赛次数
    win_count INT NOT NULL DEFAULT 0, -- 高排名次数
    best_rank INT NOT NULL DEFAULT 0, -- 历史最好排名，0表示暂无
    created_at TIMESTAMPTZ NOT NULL DEFAULT NOW(), -- 创建时间
    updated_at TIMESTAMPTZ NOT NULL DEFAULT NOW() -- 更新时间
);

CREATE INDEX IF NOT EXISTS idx_user_competition_ratings_rating
ON user_competition_ratings(rating DESC);

COMMENT ON TABLE user_competition_ratings IS '用户天梯赛竞赛分聚合表';
COMMENT ON COLUMN user_competition_ratings.rating IS '当前竞赛分';
COMMENT ON COLUMN user_competition_ratings.total_matches IS '总比赛次数';
COMMENT ON COLUMN user_competition_ratings.win_count IS '高排名次数';
COMMENT ON COLUMN user_competition_ratings.best_rank IS '历史最好排名，0表示暂无';
