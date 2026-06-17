#ifndef COMPETITIONMGR_H
#define COMPETITIONMGR_H

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <functional>

class CompetitionMgr : public QObject {
    Q_OBJECT
public:
    explicit CompetitionMgr(QObject *parent = nullptr);

    /*
     * RequestEvents请求天梯赛比赛列表
     * @param mode 比赛模式，0表示全部
     */
    Q_INVOKABLE void RequestEvents(int mode = 0);

    /*
     * RequestEventWords请求指定比赛单词
     * @param eventId 比赛ID
     */
    Q_INVOKABLE void RequestEventWords(int eventId);

    /*
     * SubmitRecord提交比赛成绩
     * @param eventId 比赛ID
     * @param durationMs 比赛耗时毫秒数
     * @param answers 答题明细
     */
    Q_INVOKABLE void SubmitRecord(int eventId, int durationMs, QVariantList answers);

    /*
     * RequestRanking请求比赛排行榜
     * @param eventId 比赛ID
     */
    Q_INVOKABLE void RequestRanking(int eventId);

    /*
     * RequestRating请求当前用户竞赛分
     */
    Q_INVOKABLE void RequestRating();

signals:
    // 天梯赛比赛列表加载完成
    void sig_competition_events_loaded(QVariantList events);
    // 天梯赛比赛单词加载完成
    void sig_competition_words_loaded(int eventId, QVariantList words);
    // 天梯赛比赛成绩提交完成
    void sig_competition_record_submitted(QVariantMap record, QVariantMap rating);
    // 天梯赛排行榜加载完成
    void sig_competition_ranking_loaded(int eventId, QVariantList records);
    // 当前用户竞赛分加载完成
    void sig_competition_rating_loaded(QVariantMap rating);
    // 天梯赛模块错误
    void sig_competitionmgr_error(QString message);

private slots:
    /*
     * slot_competition_mod_finish处理天梯赛模块HTTP回包
     * @param reqId 请求ID
     * @param data 响应数据
     */
    void slot_competition_mod_finish(int reqId, QJsonObject data);

private:
    using HttpHandler = std::function<void(const QJsonObject &data)>;

    /*
     * initCompetitionMgrHandler注册天梯赛模块回包处理函数
     */
    void initCompetitionMgrHandler();

    /*
     * handleEventsResponse处理比赛列表回包
     * @param data 响应数据
     */
    void handleEventsResponse(const QJsonObject &data);

    /*
     * handleWordsResponse处理比赛单词回包
     * @param data 响应数据
     */
    void handleWordsResponse(const QJsonObject &data);

    /*
     * handleSubmitResponse处理提交成绩回包
     * @param data 响应数据
     */
    void handleSubmitResponse(const QJsonObject &data);

    /*
     * handleRankingResponse处理排行榜回包
     * @param data 响应数据
     */
    void handleRankingResponse(const QJsonObject &data);

    /*
     * handleRatingResponse处理竞赛分回包
     * @param data 响应数据
     */
    void handleRatingResponse(const QJsonObject &data);

    /*
     * buildEventItem构造QML展示的比赛数据
     * @param event 比赛JSON数据
     */
    QVariantMap buildEventItem(const QJsonObject &event) const;

    /*
     * buildWordItem构造QML展示的比赛单词数据
     * @param word 单词JSON数据
     */
    QVariantMap buildWordItem(const QJsonObject &word) const;

    /*
     * buildRecordItem构造QML展示的比赛记录数据
     * @param record 比赛记录JSON数据
     */
    QVariantMap buildRecordItem(const QJsonObject &record) const;

    /*
     * buildRatingItem构造QML展示的竞赛分数据
     * @param rating 竞赛分JSON数据
     */
    QVariantMap buildRatingItem(const QJsonObject &rating) const;

    /*
     * saveEvents保存比赛列表到本地数据库
     * @param events 比赛JSON数组
     */
    bool saveEvents(const QJsonArray &events);

    /*
     * saveRating保存用户竞赛分到本地数据库
     * @param rating 竞赛分JSON数据
     */
    bool saveRating(const QJsonObject &rating);

    /*
     * saveRecord保存比赛记录到本地数据库
     * @param record 比赛记录JSON数据
     */
    bool saveRecord(const QJsonObject &record);

    QHash<int, HttpHandler> _handlers; // 网络请求的回包处理逻辑
};

#endif // COMPETITIONMGR_H
