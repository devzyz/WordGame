#include "competitionmgr.h"

#include "../network/httpmgr.h"
#include "../user/usermgr.h"
#include "../utils/const.h"

#include <QDebug>
#include <QJsonArray>
#include <QJsonValue>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>

namespace {
const char *kCompetition_Events = "/api/v1/competition/events";
const char *kCompetition_Words = "/api/v1/competition/words";
const char *kCompetition_Submit = "/api/v1/competition/submit";
const char *kCompetition_Ranking = "/api/v1/competition/ranking";
const char *kCompetition_Rating = "/api/v1/competition/rating";
constexpr int kCompetitionListLimit = 50;
constexpr int kCompetitionRankingLimit = 50;
const QString kLoginRequiredError = QStringLiteral("请先登录");
const QString kInvalidEventsResponseError = QStringLiteral("天梯赛列表回包格式错误");
const QString kInvalidWordsResponseError = QStringLiteral("天梯赛单词回包格式错误");
const QString kInvalidSubmitResponseError = QStringLiteral("天梯赛成绩回包格式错误");
const QString kInvalidRankingResponseError = QStringLiteral("天梯赛排行榜回包格式错误");
const QString kInvalidRatingResponseError = QStringLiteral("天梯赛积分回包格式错误");
}

/*
 * CompetitionMgr初始化天梯赛管理器
 * @param parent 父对象
 */
CompetitionMgr::CompetitionMgr(QObject *parent)
    : QObject(parent)
{
    initCompetitionMgrHandler();
    connect(HttpMgr::GetInstance().get(), &HttpMgr::sig_competition_mod_finish, this, &CompetitionMgr::slot_competition_mod_finish);
}

/*
 * RequestEvents请求天梯赛比赛列表
 * @param mode 比赛模式，0表示全部
 */
void CompetitionMgr::RequestEvents(int mode)
{
    if (UserMgr::GetInstance()->GetUserToken().isEmpty()) {
        emit sig_competitionmgr_error(kLoginRequiredError);
        return;
    }

    // 天梯赛接口统一通过JSON请求体传参，mode为0时请求全部比赛
    QJsonObject data;
    data["mode"] = mode;
    data["limit"] = kCompetitionListLimit;
    data["offset"] = 0;

    HttpMgr::GetInstance()->PostHttpJson(COMPETITION_MGR, ID_COMPETITION_EVENTS_RSP, kCompetition_Events, data);
}

/*
 * RequestEventWords请求指定比赛单词
 * @param eventId 比赛ID
 */
void CompetitionMgr::RequestEventWords(int eventId)
{
    if (UserMgr::GetInstance()->GetUserToken().isEmpty()) {
        emit sig_competitionmgr_error(kLoginRequiredError);
        return;
    }
    if (eventId <= 0) {
        emit sig_competitionmgr_error(kInvalidWordsResponseError);
        return;
    }

    QJsonObject data;
    data["eventId"] = eventId;

    HttpMgr::GetInstance()->PostHttpJson(COMPETITION_MGR, ID_COMPETITION_WORDS_RSP, kCompetition_Words, data);
}

/*
 * SubmitRecord提交比赛成绩
 * @param eventId 比赛ID
 * @param durationMs 比赛耗时毫秒数
 * @param answers 答题明细
 */
void CompetitionMgr::SubmitRecord(int eventId, int durationMs, QVariantList answers)
{
    if (UserMgr::GetInstance()->GetUserToken().isEmpty()) {
        emit sig_competitionmgr_error(kLoginRequiredError);
        return;
    }
    if (eventId <= 0 || durationMs <= 0) {
        emit sig_competitionmgr_error(kInvalidSubmitResponseError);
        return;
    }

    QJsonArray answerArray;
    for (const QVariant &answerValue : answers) {
        // QML侧传入QVariantList，这里转换为服务端统一接收的answersJSON数组
        const QVariantMap answerMap = answerValue.toMap();
        QJsonObject answerObject;
        answerObject["wordId"] = answerMap.value("wordId").toInt();
        answerObject["userAnswer"] = answerMap.value("userAnswer").toString();
        answerObject["costMs"] = answerMap.value("costMs").toInt();
        answerObject["sortOrder"] = answerMap.value("sortOrder").toInt();
        answerArray.append(answerObject);
    }

    QJsonObject data;
    data["eventId"] = eventId;
    data["durationMs"] = durationMs;
    data["answers"] = answerArray;

    HttpMgr::GetInstance()->PostHttpJson(COMPETITION_MGR, ID_COMPETITION_SUBMIT_RSP, kCompetition_Submit, data);
}

/*
 * RequestRanking请求比赛排行榜
 * @param eventId 比赛ID
 */
void CompetitionMgr::RequestRanking(int eventId)
{
    if (UserMgr::GetInstance()->GetUserToken().isEmpty()) {
        emit sig_competitionmgr_error(kLoginRequiredError);
        return;
    }
    if (eventId <= 0) {
        emit sig_competitionmgr_error(kInvalidRankingResponseError);
        return;
    }

    QJsonObject data;
    data["eventId"] = eventId;
    data["limit"] = kCompetitionRankingLimit;
    data["offset"] = 0;

    HttpMgr::GetInstance()->PostHttpJson(COMPETITION_MGR, ID_COMPETITION_RANKING_RSP, kCompetition_Ranking, data);
}

/*
 * RequestRating请求当前用户竞赛分
 */
void CompetitionMgr::RequestRating()
{
    if (UserMgr::GetInstance()->GetUserToken().isEmpty()) {
        emit sig_competitionmgr_error(kLoginRequiredError);
        return;
    }

    QJsonObject data;
    HttpMgr::GetInstance()->PostHttpJson(COMPETITION_MGR, ID_COMPETITION_RATING_RSP, kCompetition_Rating, data);
}

/*
 * slot_competition_mod_finish处理天梯赛模块HTTP回包
 * @param reqId 请求ID
 * @param data 响应数据
 */
void CompetitionMgr::slot_competition_mod_finish(int reqId, QJsonObject data)
{
    auto iterFind = _handlers.find(reqId);
    if (iterFind == _handlers.end()) {
        emit sig_competitionmgr_error("出现错误，reqId：" + QString::number(reqId) + "的回包逻辑未注册");
        return;
    }

    iterFind.value()(data);
}

/*
 * initCompetitionMgrHandler注册天梯赛模块回包处理函数
 */
void CompetitionMgr::initCompetitionMgrHandler()
{
    _handlers.insert(ID_COMPETITION_EVENTS_RSP, [this](const QJsonObject &data) {
        handleEventsResponse(data);
    });
    _handlers.insert(ID_COMPETITION_WORDS_RSP, [this](const QJsonObject &data) {
        handleWordsResponse(data);
    });
    _handlers.insert(ID_COMPETITION_SUBMIT_RSP, [this](const QJsonObject &data) {
        handleSubmitResponse(data);
    });
    _handlers.insert(ID_COMPETITION_RANKING_RSP, [this](const QJsonObject &data) {
        handleRankingResponse(data);
    });
    _handlers.insert(ID_COMPETITION_RATING_RSP, [this](const QJsonObject &data) {
        handleRatingResponse(data);
    });
}

/*
 * handleEventsResponse处理比赛列表回包
 * @param data 响应数据
 */
void CompetitionMgr::handleEventsResponse(const QJsonObject &data)
{
    const QJsonValue eventsValue = data.value("events");
    if (!eventsValue.isArray()) {
        emit sig_competitionmgr_error(kInvalidEventsResponseError);
        return;
    }

    const QJsonArray events = eventsValue.toArray();
    QVariantList list;
    for (const QJsonValue &eventValue : events) {
        if (!eventValue.isObject()) {
            emit sig_competitionmgr_error(kInvalidEventsResponseError);
            return;
        }
        list.append(buildEventItem(eventValue.toObject()));
    }

    if (!saveEvents(events)) {
        // 本地缓存失败不影响当前页面展示，后续仍可以继续使用服务端回包
        qWarning() << "保存天梯赛列表失败";
    }

    emit sig_competition_events_loaded(list);
}

/*
 * handleWordsResponse处理比赛单词回包
 * @param data 响应数据
 */
void CompetitionMgr::handleWordsResponse(const QJsonObject &data)
{
    const int eventId = data.value("eventId").toInt();
    const QJsonValue wordsValue = data.value("words");
    if (eventId <= 0 || !wordsValue.isArray()) {
        emit sig_competitionmgr_error(kInvalidWordsResponseError);
        return;
    }

    QVariantList words;
    const QJsonArray wordArray = wordsValue.toArray();
    for (const QJsonValue &wordValue : wordArray) {
        if (!wordValue.isObject()) {
            emit sig_competitionmgr_error(kInvalidWordsResponseError);
            return;
        }
        words.append(buildWordItem(wordValue.toObject()));
    }

    emit sig_competition_words_loaded(eventId, words);
}

/*
 * handleSubmitResponse处理提交成绩回包
 * @param data 响应数据
 */
void CompetitionMgr::handleSubmitResponse(const QJsonObject &data)
{
    const QJsonValue recordValue = data.value("record");
    const QJsonValue ratingValue = data.value("rating");
    if (!recordValue.isObject() || !ratingValue.isObject()) {
        emit sig_competitionmgr_error(kInvalidSubmitResponseError);
        return;
    }

    const QJsonObject record = recordValue.toObject();
    const QJsonObject rating = ratingValue.toObject();
    // 成绩和竞赛分以服务端回包为准，本地只做缓存和展示
    if (!saveRecord(record)) {
        qWarning() << "保存天梯赛成绩失败";
    }
    if (!saveRating(rating)) {
        qWarning() << "保存天梯赛积分失败";
    }

    emit sig_competition_record_submitted(buildRecordItem(record), buildRatingItem(rating));
}

/*
 * handleRankingResponse处理排行榜回包
 * @param data 响应数据
 */
void CompetitionMgr::handleRankingResponse(const QJsonObject &data)
{
    const int eventId = data.value("eventId").toInt();
    const QJsonValue recordsValue = data.value("records");
    if (eventId <= 0 || !recordsValue.isArray()) {
        emit sig_competitionmgr_error(kInvalidRankingResponseError);
        return;
    }

    QVariantList records;
    const QJsonArray recordArray = recordsValue.toArray();
    for (const QJsonValue &recordValue : recordArray) {
        if (!recordValue.isObject()) {
            emit sig_competitionmgr_error(kInvalidRankingResponseError);
            return;
        }
        records.append(buildRecordItem(recordValue.toObject()));
    }

    emit sig_competition_ranking_loaded(eventId, records);
}

/*
 * handleRatingResponse处理竞赛分回包
 * @param data 响应数据
 */
void CompetitionMgr::handleRatingResponse(const QJsonObject &data)
{
    const int userId = data.value("userId").toInt();
    if (userId <= 0) {
        emit sig_competitionmgr_error(kInvalidRatingResponseError);
        return;
    }

    if (!saveRating(data)) {
        qWarning() << "保存天梯赛积分失败";
    }

    emit sig_competition_rating_loaded(buildRatingItem(data));
}

/*
 * buildEventItem构造QML展示的比赛数据
 * @param event 比赛JSON数据
 */
QVariantMap CompetitionMgr::buildEventItem(const QJsonObject &event) const
{
    const int mode = event.value("mode").toInt();
    QVariantMap item;
    item.insert("id", event.value("id").toInt());
    item.insert("title", event.value("title").toString());
    item.insert("mode", mode);
    item.insert("modeText", mode == 1 ? QStringLiteral("限时数量") : QStringLiteral("定量耗时"));
    item.insert("bookId", event.value("bookId").toInt());
    item.insert("timeLimitSeconds", event.value("timeLimitSeconds").toInt());
    item.insert("wordLimit", event.value("wordLimit").toInt());
    item.insert("baseRating", event.value("baseRating").toInt());
    item.insert("status", event.value("status").toInt());
    return item;
}

/*
 * buildWordItem构造QML展示的比赛单词数据
 * @param word 单词JSON数据
 */
QVariantMap CompetitionMgr::buildWordItem(const QJsonObject &word) const
{
    QVariantMap item;
    item.insert("wordId", word.value("wordId").toInt());
    item.insert("word", word.value("word").toString());
    item.insert("phonetic", word.value("phonetic").toString());
    item.insert("translate", word.value("translate").toString());
    item.insert("sortOrder", word.value("sortOrder").toInt());
    return item;
}

/*
 * buildRecordItem构造QML展示的比赛记录数据
 * @param record 比赛记录JSON数据
 */
QVariantMap CompetitionMgr::buildRecordItem(const QJsonObject &record) const
{
    QVariantMap item;
    item.insert("id", record.value("id").toInt());
    item.insert("eventId", record.value("eventId").toInt());
    item.insert("userId", record.value("userId").toInt());
    item.insert("username", record.value("username").toString());
    item.insert("mode", record.value("mode").toInt());
    item.insert("totalWords", record.value("totalWords").toInt());
    item.insert("correctCount", record.value("correctCount").toInt());
    item.insert("wrongCount", record.value("wrongCount").toInt());
    item.insert("skipCount", record.value("skipCount").toInt());
    item.insert("durationMs", record.value("durationMs").toInt());
    item.insert("accuracy", record.value("accuracy").toDouble());
    item.insert("matchScore", record.value("matchScore").toInt());
    item.insert("rankNo", record.value("rankNo").toInt());
    item.insert("ratingBefore", record.value("ratingBefore").toInt());
    item.insert("ratingDelta", record.value("ratingDelta").toInt());
    item.insert("ratingAfter", record.value("ratingAfter").toInt());
    return item;
}

/*
 * buildRatingItem构造QML展示的竞赛分数据
 * @param rating 竞赛分JSON数据
 */
QVariantMap CompetitionMgr::buildRatingItem(const QJsonObject &rating) const
{
    QVariantMap item;
    item.insert("userId", rating.value("userId").toInt());
    item.insert("rating", rating.value("rating").toInt());
    item.insert("totalMatches", rating.value("totalMatches").toInt());
    item.insert("winCount", rating.value("winCount").toInt());
    item.insert("bestRank", rating.value("bestRank").toInt());
    return item;
}

/*
 * saveEvents保存比赛列表到本地数据库
 * @param events 比赛JSON数组
 */
bool CompetitionMgr::saveEvents(const QJsonArray &events)
{
    QSqlDatabase db = QSqlDatabase::database();
    if (!db.transaction()) {
        qWarning() << "开启天梯赛列表事务失败:" << db.lastError();
        return false;
    }

    for (const QJsonValue &eventValue : events) {
        const QJsonObject event = eventValue.toObject();
        // server_event_id目前只有普通索引，因此使用先更新再插入的方式兼容旧库
        QSqlQuery updateQuery(db);
        updateQuery.prepare(R"SQL(
            UPDATE competition_events
            SET title = :title,
                mode = :mode,
                server_book_id = :server_book_id,
                time_limit_seconds = :time_limit_seconds,
                word_limit = :word_limit,
                base_rating = :base_rating,
                status = :status,
                updated_at = CURRENT_TIMESTAMP
            WHERE server_event_id = :server_event_id
        )SQL");
        updateQuery.bindValue(":server_event_id", event.value("id").toInt());
        updateQuery.bindValue(":title", event.value("title").toString());
        updateQuery.bindValue(":mode", event.value("mode").toInt());
        updateQuery.bindValue(":server_book_id", event.value("bookId").toInt());
        updateQuery.bindValue(":time_limit_seconds", event.value("timeLimitSeconds").toInt());
        updateQuery.bindValue(":word_limit", event.value("wordLimit").toInt());
        updateQuery.bindValue(":base_rating", event.value("baseRating").toInt());
        updateQuery.bindValue(":status", event.value("status").toInt());
        if (!updateQuery.exec()) {
            qWarning() << "保存天梯赛比赛失败:" << updateQuery.lastError();
            db.rollback();
            return false;
        }
        if (updateQuery.numRowsAffected() > 0) {
            continue;
        }

        QSqlQuery insertQuery(db);
        insertQuery.prepare(R"SQL(
            INSERT INTO competition_events (
                server_event_id, title, mode, book_id, server_book_id,
                time_limit_seconds, word_limit, base_rating, status, created_at, updated_at
            )
            VALUES (
                :server_event_id, :title, :mode, 0, :server_book_id,
                :time_limit_seconds, :word_limit, :base_rating, :status, CURRENT_TIMESTAMP, CURRENT_TIMESTAMP
            )
        )SQL");
        insertQuery.bindValue(":server_event_id", event.value("id").toInt());
        insertQuery.bindValue(":title", event.value("title").toString());
        insertQuery.bindValue(":mode", event.value("mode").toInt());
        insertQuery.bindValue(":server_book_id", event.value("bookId").toInt());
        insertQuery.bindValue(":time_limit_seconds", event.value("timeLimitSeconds").toInt());
        insertQuery.bindValue(":word_limit", event.value("wordLimit").toInt());
        insertQuery.bindValue(":base_rating", event.value("baseRating").toInt());
        insertQuery.bindValue(":status", event.value("status").toInt());
        if (!insertQuery.exec()) {
            qWarning() << "插入天梯赛比赛失败:" << insertQuery.lastError();
            db.rollback();
            return false;
        }
    }

    if (!db.commit()) {
        qWarning() << "提交天梯赛列表事务失败:" << db.lastError();
        return false;
    }

    return true;
}

/*
 * saveRating保存用户竞赛分到本地数据库
 * @param rating 竞赛分JSON数据
 */
bool CompetitionMgr::saveRating(const QJsonObject &rating)
{
    QSqlQuery query(QSqlDatabase::database());
    query.prepare(R"SQL(
        INSERT INTO user_competition_ratings (
            user_id, rating, total_matches, win_count, best_rank, updated_at
        )
        VALUES (
            :user_id, :rating, :total_matches, :win_count, :best_rank, CURRENT_TIMESTAMP
        )
        ON CONFLICT(user_id) DO UPDATE SET
            rating = excluded.rating,
            total_matches = excluded.total_matches,
            win_count = excluded.win_count,
            best_rank = excluded.best_rank,
            updated_at = CURRENT_TIMESTAMP
    )SQL");
    query.bindValue(":user_id", rating.value("userId").toInt());
    query.bindValue(":rating", rating.value("rating").toInt());
    query.bindValue(":total_matches", rating.value("totalMatches").toInt());
    query.bindValue(":win_count", rating.value("winCount").toInt());
    query.bindValue(":best_rank", rating.value("bestRank").toInt());
    if (!query.exec()) {
        qWarning() << "保存用户天梯赛积分失败:" << query.lastError();
        return false;
    }

    return true;
}

/*
 * saveRecord保存比赛记录到本地数据库
 * @param record 比赛记录JSON数据
 */
bool CompetitionMgr::saveRecord(const QJsonObject &record)
{
    QSqlQuery query(QSqlDatabase::database());
    query.prepare(R"SQL(
        INSERT INTO competition_records (
            server_record_id, server_event_id, user_id, mode, total_words,
            correct_count, wrong_count, skip_count, duration_ms, accuracy,
            match_score, rank_no, rating_before, rating_delta, rating_after,
            status, finished_at, updated_at
        )
        VALUES (
            :server_record_id, :server_event_id, :user_id, :mode, :total_words,
            :correct_count, :wrong_count, :skip_count, :duration_ms, :accuracy,
            :match_score, :rank_no, :rating_before, :rating_delta, :rating_after,
            1, CURRENT_TIMESTAMP, CURRENT_TIMESTAMP
        )
    )SQL");
    query.bindValue(":server_record_id", record.value("id").toInt());
    query.bindValue(":server_event_id", record.value("eventId").toInt());
    query.bindValue(":user_id", record.value("userId").toInt());
    query.bindValue(":mode", record.value("mode").toInt());
    query.bindValue(":total_words", record.value("totalWords").toInt());
    query.bindValue(":correct_count", record.value("correctCount").toInt());
    query.bindValue(":wrong_count", record.value("wrongCount").toInt());
    query.bindValue(":skip_count", record.value("skipCount").toInt());
    query.bindValue(":duration_ms", record.value("durationMs").toInt());
    query.bindValue(":accuracy", record.value("accuracy").toDouble());
    query.bindValue(":match_score", record.value("matchScore").toInt());
    query.bindValue(":rank_no", record.value("rankNo").toInt());
    query.bindValue(":rating_before", record.value("ratingBefore").toInt());
    query.bindValue(":rating_delta", record.value("ratingDelta").toInt());
    query.bindValue(":rating_after", record.value("ratingAfter").toInt());
    if (!query.exec()) {
        qWarning() << "保存天梯赛比赛记录失败:" << query.lastError();
        return false;
    }

    return true;
}
