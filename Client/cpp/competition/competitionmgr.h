#ifndef COMPETITIONMGR_H
#define COMPETITIONMGR_H

#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <functional>

class CompetitionMgr : public QObject
{
    Q_OBJECT

public:
    explicit CompetitionMgr(QObject *parent = nullptr);

    Q_INVOKABLE void RequestEvents(int mode = 0);
    Q_INVOKABLE void RequestEventWords(int eventId, int limit = 10);
    Q_INVOKABLE void SubmitRecord(int eventId, int durationMs, QVariantList answers);
    Q_INVOKABLE void RequestRating();

signals:
    void sig_competition_events_loaded(QVariantList events);
    void sig_competition_words_loaded(int eventId, QVariantList words);
    void sig_competition_record_submitted(QVariantMap record, QVariantMap rating);
    void sig_competition_rating_loaded(QVariantMap rating);
    void sig_competitionmgr_error(QString message);

private slots:
    void slot_competition_mod_finish(int reqId, QJsonObject data);

private:
    using HttpHandler = std::function<void(const QJsonObject &data)>;

    void initCompetitionMgrHandler();
    void handleEventsResponse(const QJsonObject &data);
    void handleWordsResponse(const QJsonObject &data);
    void handleSubmitResponse(const QJsonObject &data);
    void handleRatingResponse(const QJsonObject &data);
    QVariantMap buildEventItem(const QJsonObject &event) const;
    QVariantMap buildWordItem(const QJsonObject &word) const;
    QVariantMap buildRecordItem(const QJsonObject &record) const;
    QVariantMap buildRatingItem(const QJsonObject &rating) const;

    QHash<int, HttpHandler> _handlers;
};

#endif // COMPETITIONMGR_H
