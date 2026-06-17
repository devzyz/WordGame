-- user_competition_ratings 保存客户端本地缓存的用户竞赛分统计。
-- 该表由 /api/v1/competition/rating 和提交成绩回包刷新。
CREATE TABLE IF NOT EXISTS user_competition_ratings (
    id INTEGER PRIMARY KEY AUTOINCREMENT, -- 本地竞赛分记录ID
    user_id INTEGER NOT NULL UNIQUE, -- 服务端用户ID
    rating INTEGER NOT NULL DEFAULT 1000, -- 当前竞赛分
    total_matches INTEGER NOT NULL DEFAULT 0, -- 总比赛次数
    win_count INTEGER NOT NULL DEFAULT 0, -- 高排名次数
    best_rank INTEGER NOT NULL DEFAULT 0, -- 历史最好排名，0表示暂无
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, -- 创建时间
    updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP -- 更新时间
);

CREATE INDEX IF NOT EXISTS idx_local_user_competition_ratings_rating
ON user_competition_ratings(rating DESC);
