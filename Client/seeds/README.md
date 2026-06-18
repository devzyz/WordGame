# 客户端内置词书 seed 数据库

`book_seed.db` 是安装包自带的只读种子库，用于首次初始化或 seed 版本升级时，把内置词书导入用户数据目录下的运行库 `WordBank.db`。

运行库仍然只保存在用户数据目录中，seed 库不直接作为运行库使用。

## 表结构

### seed_books

保存内置词书元信息。

### seed_words

保存内置单词基础信息。

### seed_book_words

保存内置词书和单词的关系，以及默认翻译和排序。

## 导入规则

- 导入后的词书写入运行库 `books`，并标记为 `is_system = 1`。
- 内置词书默认 `owner_user_id = 0`、`source_type = 2`。
- 内置词书默认不允许更新和删除：`allow_update = 0`、`allow_delete = 0`。
- 导入成功后写入 `local_meta.book_seed_version`。
