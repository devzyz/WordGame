-- competition_record_words 保存客户端本地比赛单题答题明细快照。
-- 当前提交成绩后主要保存汇总记录，该表预留给成绩复盘和离线明细展示。
CREATE TABLE IF NOT EXISTS competition_record_words (
    id INTEGER PRIMARY KEY AUTOINCREMENT, -- 本地答题明细ID
    record_id INTEGER NOT NULL, -- 本地比赛记录ID
    server_record_id INTEGER, -- 服务端比赛记录ID
    server_event_id INTEGER NOT NULL, -- 服务端比赛ID
    user_id INTEGER NOT NULL, -- 服务端用户ID
    word_id INTEGER NOT NULL, -- 单词ID，优先对应服务端 words.id
    word TEXT NOT NULL, -- 单词内容快照
    correct_answer TEXT NOT NULL DEFAULT '', -- 服务端判定的正确答案
    user_answer TEXT NOT NULL DEFAULT '', -- 用户提交答案
    is_correct INTEGER NOT NULL DEFAULT 0, -- 是否正确，1正确，0错误
    cost_ms INTEGER NOT NULL DEFAULT 0, -- 单题耗时毫秒数
    sort_order INTEGER NOT NULL DEFAULT 0, -- 答题顺序
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, -- 创建时间
    updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP -- 更新时间
);

CREATE INDEX IF NOT EXISTS idx_local_competition_record_words_record_id
ON competition_record_words(record_id);

CREATE INDEX IF NOT EXISTS idx_local_competition_record_words_event_user
ON competition_record_words(server_event_id, user_id);
