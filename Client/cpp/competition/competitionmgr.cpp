#include "competitionmgr.h"

#include "../network/httpmgr.h"
#include "../user/usermgr.h"
#include "../utils/const.h"

#include <QJsonArray>
#include <QJsonValue>
#include <QVariantMap>

namespace {
const char *kCompetition_Events = "/api/v1/competition/events";
const char *kCompetition_Words = "/api/v1/competition/words";
const char *kCompetition_Submit = "/api/v1/competition/submit";
const char *kCompetition_Rating = "/api/v1/competition/rating";
constexpr int kCompetitionListLimit = 50;
constexpr int kDefaultWordLimit = 10;

const QString kLoginRequiredError = QStringLiteral("请先登录");
const QString kInvalidEventsResponseError = QStringLiteral("天梯赛列表回包格式错误");
const QString kInvalidWordsResponseError = QStringLiteral("天梯赛单词回包格式错误");
const QString kInvalidSubmitResponseError = QStringLiteral("天梯赛成绩回包格式错误");
const QString kInvalidRatingResponseError = QStringLiteral("天梯赛积分回包格式错误");
}

CompetitionMgr::CompetitionMgr(QObject *parent)
    : QObject(parent)
{
    initCompetitionMgrHandler();
    connect(HttpMgr::GetInstance().get(), &HttpMgr::sig_competition_mod_finish, this, &CompetitionMgr::slot_competition_mod_finish);
}

void CompetitionMgr::RequestEvents(int mode)
{
    if (UserMgr::GetInstance()->GetUserToken().isEmpty()) {
        emit sig_competitionmgr_error(kLoginRequiredError);
        return;
    }

    QJsonObject data;
    data["mode"] = mode;
    data["limit"] = kCompetitionListLimit;
    data["offset"] = 0;

    HttpMgr::GetInstance()->PostHttpJson(COMPETITION_MGR, ID_COMPETITION_EVENTS_RSP, kCompetition_Events, data);
}

void CompetitionMgr::RequestEventWords(int eventId, int limit)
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
    data["limit"] = limit > 0 ? limit : kDefaultWordLimit;

    HttpMgr::GetInstance()->PostHttpJson(COMPETITION_MGR, ID_COMPETITION_WORDS_RSP, kCompetition_Words, data);
}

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

void CompetitionMgr::RequestRating()
{
    if (UserMgr::GetInstance()->GetUserToken().isEmpty()) {
        emit sig_competitionmgr_error(kLoginRequiredError);
        return;
    }

    QJsonObject data;
    HttpMgr::GetInstance()->PostHttpJson(COMPETITION_MGR, ID_COMPETITION_RATING_RSP, kCompetition_Rating, data);
}

void CompetitionMgr::slot_competition_mod_finish(int reqId, QJsonObject data)
{
    auto iterFind = _handlers.find(reqId);
    if (iterFind == _handlers.end()) {
        emit sig_competitionmgr_error(QStringLiteral("出现错误，reqId：%1的回包逻辑未注册").arg(reqId));
        return;
    }

    iterFind.value()(data);
}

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
    _handlers.insert(ID_COMPETITION_RATING_RSP, [this](const QJsonObject &data) {
        handleRatingResponse(data);
    });
}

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

    emit sig_competition_events_loaded(list);
}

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
    emit sig_competition_record_submitted(buildRecordItem(record), buildRatingItem(rating));
}

void CompetitionMgr::handleRatingResponse(const QJsonObject &data)
{
    const int userId = data.value("userId").toInt();
    if (userId <= 0) {
        emit sig_competitionmgr_error(kInvalidRatingResponseError);
        return;
    }

    emit sig_competition_rating_loaded(buildRatingItem(data));
}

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

QVariantMap CompetitionMgr::buildRatingItem(const QJsonObject &rating) const
{
    QVariantMap item;
    item.insert("userId", rating.value("userId").toInt());
    item.insert("rating", rating.value("rating").toInt());
    item.insert("totalMatches", rating.value("totalMatches").toInt());
    return item;
}
