-- book_words 保存客户端本地词书与单词的关系。
-- 一条记录表示某本词书包含某个单词，并保存该单词在这本词书内的默认翻译和排序。
CREATE TABLE IF NOT EXISTS book_words (
    id INTEGER PRIMARY KEY AUTOINCREMENT, -- 本地词书单词关系ID
    book_id INTEGER NOT NULL REFERENCES books(id) ON DELETE CASCADE, -- 本地词书ID
    word_id INTEGER NOT NULL REFERENCES words(id) ON DELETE RESTRICT, -- 本地单词ID
    translate TEXT NOT NULL DEFAULT '', -- 该词书内该单词的默认翻译
    sort_order INTEGER NOT NULL DEFAULT 0, -- 该词书内的单词顺序
    status INTEGER NOT NULL DEFAULT 1, -- 状态，1正常，2删除或隐藏
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, -- 创建时间
    updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, -- 更新时间
    UNIQUE(book_id, word_id) -- 同一本词书内不能重复绑定同一个单词
);

CREATE INDEX IF NOT EXISTS idx_book_words_book_id
ON book_words(book_id);

CREATE INDEX IF NOT EXISTS idx_book_words_word_id
ON book_words(word_id);

CREATE INDEX IF NOT EXISTS idx_book_words_book_order
ON book_words(book_id, sort_order, id);

