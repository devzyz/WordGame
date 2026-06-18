-- competition_events 保存天梯赛比赛活动配置。
-- 服务端只向客户端返回 status=1 的比赛，mode=1 表示限时数量，mode=2 表示定量耗时。
CREATE TABLE IF NOT EXISTS competition_events (
    id BIGSERIAL PRIMARY KEY, -- 比赛ID
    title VARCHAR(128) NOT NULL, -- 比赛标题
    mode SMALLINT NOT NULL, -- 比赛模式，1限时数量，2定量耗时
    book_id BIGINT NOT NULL REFERENCES books(id) ON DELETE RESTRICT, -- 关联官方词书ID
    time_limit_seconds INT NOT NULL DEFAULT 0, -- 限定时间秒数
    word_limit INT NOT NULL DEFAULT 0, -- 限定单词数量
    base_rating INT NOT NULL DEFAULT 1000, -- 本场比赛基准竞赛分
    status SMALLINT NOT NULL DEFAULT 1, -- 状态，1启用，2停用，3结束
    start_at TIMESTAMPTZ, -- 比赛开始时间
    end_at TIMESTAMPTZ, -- 比赛结束时间
    created_at TIMESTAMPTZ NOT NULL DEFAULT NOW(), -- 创建时间
    updated_at TIMESTAMPTZ NOT NULL DEFAULT NOW() -- 更新时间
);

CREATE INDEX IF NOT EXISTS idx_competition_events_status_mode
ON competition_events(status, mode, id DESC);

CREATE INDEX IF NOT EXISTS idx_competition_events_book_id
ON competition_events(book_id);

COMMENT ON TABLE competition_events IS '天梯赛比赛活动配置表';
COMMENT ON COLUMN competition_events.mode IS '比赛模式，1限时数量，2定量耗时';
COMMENT ON COLUMN competition_events.book_id IS '比赛关联的词书ID';
COMMENT ON COLUMN competition_events.base_rating IS '本场比赛的基准竞赛分';
COMMENT ON COLUMN competition_events.status IS '状态，1启用，2停用，3结束';
