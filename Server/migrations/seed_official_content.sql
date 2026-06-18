BEGIN;

WITH official_words(sort_order, word, phonetic, translate) AS (
    VALUES
        (1, 'apple', '/ˈæpəl/', '苹果'),
        (2, 'banana', '/bəˈnænə/', '香蕉'),
        (3, 'orange', '/ˈɔːrɪndʒ/', '橙子'),
        (4, 'grape', '/ɡreɪp/', '葡萄'),
        (5, 'water', '/ˈwɔːtər/', '水'),
        (6, 'school', '/skuːl/', '学校'),
        (7, 'teacher', '/ˈtiːtʃər/', '老师'),
        (8, 'student', '/ˈstuːdənt/', '学生'),
        (9, 'computer', '/kəmˈpjuːtər/', '电脑'),
        (10, 'language', '/ˈlæŋɡwɪdʒ/', '语言'),
        (11, 'family', '/ˈfæməli/', '家庭'),
        (12, 'friend', '/frend/', '朋友'),
        (13, 'morning', '/ˈmɔːrnɪŋ/', '早晨'),
        (14, 'evening', '/ˈiːvnɪŋ/', '晚上'),
        (15, 'window', '/ˈwɪndoʊ/', '窗户'),
        (16, 'picture', '/ˈpɪktʃər/', '图片'),
        (17, 'market', '/ˈmɑːrkɪt/', '市场'),
        (18, 'travel', '/ˈtrævəl/', '旅行'),
        (19, 'answer', '/ˈænsər/', '回答'),
        (20, 'future', '/ˈfjuːtʃər/', '未来')
),
existing_book AS (
    SELECT id
    FROM books
    WHERE owner_user_id = 0
      AND source_type = 2
      AND title = '基础英语词汇'
    ORDER BY id
    LIMIT 1
),
inserted_book AS (
    INSERT INTO books (
        owner_user_id, source_type, title, description, category, language,
        version, word_count, status, created_at, updated_at
    )
    SELECT
        0, 2, '基础英语词汇', '系统内置官方词书，包含常用基础英语单词。', 1, 'en',
        1, (SELECT COUNT(*) FROM official_words), 1, NOW(), NOW()
    WHERE NOT EXISTS (SELECT 1 FROM existing_book)
    RETURNING id
),
book_row AS (
    SELECT id FROM existing_book
    UNION ALL
    SELECT id FROM inserted_book
),
upsert_words AS (
    INSERT INTO words (word, phonetic, created_at, updated_at)
    SELECT word, phonetic, NOW(), NOW()
    FROM official_words
    ON CONFLICT (word) DO UPDATE SET
        phonetic = EXCLUDED.phonetic,
        updated_at = NOW()
    RETURNING id, word
)
INSERT INTO book_words (book_id, word_id, translate, sort_order, status, created_at, updated_at)
SELECT b.id, w.id, ow.translate, ow.sort_order, 1, NOW(), NOW()
FROM book_row b
INNER JOIN upsert_words w ON TRUE
INNER JOIN official_words ow ON ow.word = w.word
ON CONFLICT (book_id, word_id) DO UPDATE SET
    translate = EXCLUDED.translate,
    sort_order = EXCLUDED.sort_order,
    status = 1,
    updated_at = NOW();

UPDATE books
SET description = '系统内置官方词书，包含常用基础英语单词。',
    category = 1,
    language = 'en',
    version = 1,
    word_count = 20,
    status = 1,
    updated_at = NOW()
WHERE owner_user_id = 0
  AND source_type = 2
  AND title = '基础英语词汇';

WITH official_book AS (
    SELECT id
    FROM books
    WHERE owner_user_id = 0
      AND source_type = 2
      AND title = '基础英语词汇'
    ORDER BY id
    LIMIT 1
),
existing_event AS (
    SELECT e.id
    FROM competition_events e
    INNER JOIN official_book b ON b.id = e.book_id
    WHERE e.title = '一分钟计数挑战'
      AND e.mode = 1
    ORDER BY e.id
    LIMIT 1
),
inserted_event AS (
    INSERT INTO competition_events (
        title, mode, book_id, time_limit_seconds, word_limit,
        base_rating, status, created_at, updated_at
    )
    SELECT '一分钟计数挑战', 1, b.id, 60, 10, 1000, 1, NOW(), NOW()
    FROM official_book b
    WHERE NOT EXISTS (SELECT 1 FROM existing_event)
    RETURNING id
),
event_row AS (
    SELECT id FROM existing_event
    UNION ALL
    SELECT id FROM inserted_event
),
event_words AS (
    SELECT w.id AS word_id, w.word, w.phonetic, bw.translate, bw.sort_order
    FROM official_book b
    INNER JOIN book_words bw ON bw.book_id = b.id AND bw.status = 1
    INNER JOIN words w ON w.id = bw.word_id
    ORDER BY bw.sort_order, bw.id
    LIMIT 10
)
INSERT INTO competition_event_words (
    event_id, word_id, word, phonetic, translate, sort_order, created_at, updated_at
)
SELECT e.id, ew.word_id, ew.word, ew.phonetic, ew.translate, ew.sort_order, NOW(), NOW()
FROM event_row e
INNER JOIN event_words ew ON TRUE
ON CONFLICT (event_id, word_id) DO UPDATE SET
    word = EXCLUDED.word,
    phonetic = EXCLUDED.phonetic,
    translate = EXCLUDED.translate,
    sort_order = EXCLUDED.sort_order,
    updated_at = NOW();

UPDATE competition_events e
SET time_limit_seconds = 60,
    word_limit = 10,
    base_rating = 1000,
    status = 1,
    updated_at = NOW()
FROM books b
WHERE e.book_id = b.id
  AND b.owner_user_id = 0
  AND b.source_type = 2
  AND b.title = '基础英语词汇'
  AND e.title = '一分钟计数挑战'
  AND e.mode = 1;

WITH official_book AS (
    SELECT id
    FROM books
    WHERE owner_user_id = 0
      AND source_type = 2
      AND title = '基础英语词汇'
    ORDER BY id
    LIMIT 1
),
existing_event AS (
    SELECT e.id
    FROM competition_events e
    INNER JOIN official_book b ON b.id = e.book_id
    WHERE e.title = '十词速度挑战'
      AND e.mode = 2
    ORDER BY e.id
    LIMIT 1
),
inserted_event AS (
    INSERT INTO competition_events (
        title, mode, book_id, time_limit_seconds, word_limit,
        base_rating, status, created_at, updated_at
    )
    SELECT '十词速度挑战', 2, b.id, 0, 10, 1000, 1, NOW(), NOW()
    FROM official_book b
    WHERE NOT EXISTS (SELECT 1 FROM existing_event)
    RETURNING id
),
event_row AS (
    SELECT id FROM existing_event
    UNION ALL
    SELECT id FROM inserted_event
),
event_words AS (
    SELECT w.id AS word_id, w.word, w.phonetic, bw.translate, bw.sort_order
    FROM official_book b
    INNER JOIN book_words bw ON bw.book_id = b.id AND bw.status = 1
    INNER JOIN words w ON w.id = bw.word_id
    ORDER BY bw.sort_order, bw.id
    LIMIT 10
)
INSERT INTO competition_event_words (
    event_id, word_id, word, phonetic, translate, sort_order, created_at, updated_at
)
SELECT e.id, ew.word_id, ew.word, ew.phonetic, ew.translate, ew.sort_order, NOW(), NOW()
FROM event_row e
INNER JOIN event_words ew ON TRUE
ON CONFLICT (event_id, word_id) DO UPDATE SET
    word = EXCLUDED.word,
    phonetic = EXCLUDED.phonetic,
    translate = EXCLUDED.translate,
    sort_order = EXCLUDED.sort_order,
    updated_at = NOW();

UPDATE competition_events e
SET time_limit_seconds = 0,
    word_limit = 10,
    base_rating = 1000,
    status = 1,
    updated_at = NOW()
FROM books b
WHERE e.book_id = b.id
  AND b.owner_user_id = 0
  AND b.source_type = 2
  AND b.title = '基础英语词汇'
  AND e.title = '十词速度挑战'
  AND e.mode = 2;

COMMIT;
