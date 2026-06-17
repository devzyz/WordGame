-- words 保存客户端本地单词基础信息。
-- 该表只描述单词本身，不表达单词属于哪一本词书。
CREATE TABLE IF NOT EXISTS words (
    id INTEGER PRIMARY KEY AUTOINCREMENT, -- 本地单词ID
    server_word_id INTEGER, -- 服务端 words.id，本地未上传单词可为空
    word TEXT NOT NULL, -- 单词文本
    phonetic TEXT NOT NULL DEFAULT '', -- 音标
    audio TEXT NOT NULL DEFAULT '', -- 音频地址或资源标识
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, -- 创建时间
    updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP -- 更新时间
);

CREATE UNIQUE INDEX IF NOT EXISTS idx_words_server_word_id
ON words(server_word_id)
WHERE server_word_id IS NOT NULL;

CREATE UNIQUE INDEX IF NOT EXISTS idx_words_word
ON words(word);

