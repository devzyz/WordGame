-- book_words 保存词书与单词的关系。
-- 一条记录表示某本书包含某个单词，并保存该单词在这本书内的默认翻译和排序。
CREATE TABLE IF NOT EXISTS book_words (
    id BIGSERIAL PRIMARY KEY, -- 词书单词关系ID
    book_id BIGINT NOT NULL REFERENCES books(id) ON DELETE CASCADE, -- 词书ID
    word_id BIGINT NOT NULL REFERENCES words(id) ON DELETE RESTRICT, -- 单词ID
    translate TEXT NOT NULL DEFAULT '', -- 该词书内该单词的默认翻译
    sort_order INT NOT NULL DEFAULT 0, -- 该词书内的单词顺序
    status SMALLINT NOT NULL DEFAULT 1, -- 状态，1正常，2删除或停用
    created_at TIMESTAMPTZ NOT NULL DEFAULT NOW(), -- 创建时间
    updated_at TIMESTAMPTZ NOT NULL DEFAULT NOW(), -- 更新时间
    UNIQUE(book_id, word_id) -- 同一本词书内不能重复绑定同一个单词
);

CREATE INDEX IF NOT EXISTS idx_book_words_book_id ON book_words(book_id);
CREATE INDEX IF NOT EXISTS idx_book_words_word_id ON book_words(word_id);
CREATE INDEX IF NOT EXISTS idx_book_words_book_order ON book_words(book_id, sort_order, id);

COMMENT ON TABLE book_words IS '词书单词关系表，保存某本书包含哪个单词';
COMMENT ON COLUMN book_words.book_id IS '词书ID';
COMMENT ON COLUMN book_words.word_id IS '单词ID';
COMMENT ON COLUMN book_words.translate IS '该词书内该单词的默认翻译';
COMMENT ON COLUMN book_words.sort_order IS '该词书内的单词顺序';
COMMENT ON COLUMN book_words.status IS '状态，1正常，2删除或停用';
