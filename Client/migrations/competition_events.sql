-- competition_events 保存客户端本地缓存的服务端比赛活动配置。
-- 客户端以本地自增 id 作为缓存主键，以 server_event_id 对应服务端 competition_events.id。
CREATE TABLE IF NOT EXISTS competition_events (
    id INTEGER PRIMARY KEY AUTOINCREMENT, -- 本地比赛ID
    server_event_id INTEGER, -- 服务端比赛ID
    title TEXT NOT NULL, -- 比赛标题
    mode INTEGER NOT NULL, -- 比赛模式，1限时数量，2定量耗时
    book_id INTEGER NOT NULL DEFAULT 0, -- 本地词书ID，未映射时为0
    server_book_id INTEGER NOT NULL DEFAULT 0, -- 服务端词书ID
    time_limit_seconds INTEGER NOT NULL DEFAULT 0, -- 限定时间，单位秒
    word_limit INTEGER NOT NULL DEFAULT 0, -- 限定单词数量
    base_rating INTEGER NOT NULL DEFAULT 1000, -- 本场比赛基准竞赛分
    status INTEGER NOT NULL DEFAULT 1, -- 状态，1启用，2停用，3结束
    start_at TEXT, -- 比赛开始时间
    end_at TEXT, -- 比赛结束时间
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, -- 创建时间
    updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP -- 更新时间
);

CREATE INDEX IF NOT EXISTS idx_local_competition_events_server_id
ON competition_events(server_event_id);

CREATE INDEX IF NOT EXISTS idx_local_competition_events_status_mode
ON competition_events(status, mode);
