// SPDX-License-Identifier: Apache-2.0
#include "GoogleHealth.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTimer>
#include <QtTest>
#include <cstring>

using namespace GoogleHealth;
namespace {
const QDate Day(2026, 12, 25);

QJsonObject civil(QDate date) {
    return {{"date", QJsonObject{{"year", date.year()}, {"month", date.month()}, {"day", date.day()}}},
            {"time", QJsonObject{}}};
}

QByteArray encode(const QJsonObject &object) {
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

QJsonObject bucket(const QString &group, const QString &field, const QJsonValue &value) {
    return {{"civilStartTime", civil(Day)}, {"civilEndTime", civil(Day.addDays(1))},
            {group, QJsonObject{{field, value}}}};
}

Response rollup(const QJsonArray &rows) {
    return {200, encode({{"rollupDataPoints", rows}})};
}

QJsonObject sleepRow(bool main, QDate day, QString minutes) {
    return {{"sleep", QJsonObject{
        {"interval", QJsonObject{{"civilEndTime", civil(day)}}},
        {"metadata", QJsonObject{{"mainSleep", main}}},
        {"summary", QJsonObject{{"minutesAsleep", minutes}}}}}};
}

Response sleepRows(const QJsonArray &rows) {
    return {200, encode({{"dataPoints", rows}})};
}

class FakeReply : public QNetworkReply {
public:
    FakeReply(const QNetworkRequest &request, QByteArray payload, int status, QObject *parent)
        : QNetworkReply(parent), data(std::move(payload)) {
        setRequest(request);
        setUrl(request.url());
        setAttribute(QNetworkRequest::HttpStatusCodeAttribute, status);
        open(QIODevice::ReadOnly | QIODevice::Unbuffered);
        if (status == 403)
            setError(QNetworkReply::ContentAccessDenied, QStringLiteral("synthetic"));
        QTimer::singleShot(0, this, [this] {
            emit readyRead();
            if (!isFinished()) {
                setFinished(true);
                emit finished();
            }
        });
    }
    void abort() override {
        setError(QNetworkReply::OperationCanceledError, QStringLiteral("synthetic"));
        setFinished(true);
        emit finished();
    }
    qint64 bytesAvailable() const override { return data.size() + QNetworkReply::bytesAvailable(); }
protected:
    qint64 readData(char *destination, qint64 maximum) override {
        const auto count = qMin(maximum, qint64(data.size()));
        if (!count)
            return -1;
        std::memcpy(destination, data.constData(), size_t(count));
        data.remove(0, count);
        return count;
    }
private:
    QByteArray data;
};

class FakeManager : public QNetworkAccessManager {
public:
    int calls = 0;
    int status = 200;
    int denyAt = 0;
    QByteArray payload = "{}";
protected:
    QNetworkReply *createRequest(Operation operation, const QNetworkRequest &request, QIODevice *outgoing) override {
        ++calls;
        Q_ASSERT(request.url().scheme() == "https");
        Q_ASSERT(request.url().host() == "health.googleapis.com");
        Q_ASSERT(request.rawHeader("Authorization") == "Bearer synthetic.token");
        Q_ASSERT(request.attribute(QNetworkRequest::RedirectPolicyAttribute).toInt() == QNetworkRequest::ManualRedirectPolicy);
        Q_ASSERT(operation == (outgoing ? PostOperation : GetOperation));
        return new FakeReply(request, payload, calls == denyAt ? 401 : status, this);
    }
};
}

class GoogleHealthTest : public QObject {
    Q_OBJECT
private slots:
    void requestsAreReadOnly() {
        for (int id : {0, 1, 7}) {
            const auto plan = request(id, Day);
            QCOMPARE(plan.url.host(), QStringLiteral("health.googleapis.com"));
            QVERIFY(plan.url.path().endsWith("dataPoints:dailyRollUp"));
            QCOMPARE(QJsonDocument::fromJson(plan.body).object().value("dataSourceFamily").toString(),
                     QStringLiteral("users/me/dataSourceFamilies/all-sources"));
        }
        const auto sleep = request(2, Day);
        QVERIFY(sleep.body.isEmpty());
        QVERIFY(sleep.url.path().endsWith("dataPoints:reconcile"));
        QVERIFY(sleep.url.query().contains("civil_end_time"));
        QVERIFY(request(99, Day).url.isEmpty());
        QVERIFY(request(0, {}).url.isEmpty());
    }

    void rollupsAndMissing() {
        const auto steps = bucket("steps", "countSum", "0");
        QCOMPARE(parse(0, Day, rollup({steps})).value, 0);
        QCOMPARE(parse(1, Day, rollup({bucket("heartRate", "beatsPerMinuteAvg", 74.2)})).value, 74);
        QCOMPARE(parse(7, Day, rollup({bucket("distance", "millimetersSum", "1609344")})).value, 100);
        auto noData = steps;
        noData.remove("steps");
        QCOMPARE(parse(0, Day, rollup({noData})).status, Status::Missing);
        QCOMPARE(parse(0, Day, rollup({})).status, Status::Missing);
        QCOMPARE(parse(0, Day, rollup({steps, steps})).status, Status::Held);
        auto wrongDay = steps;
        wrongDay["civilEndTime"] = civil(Day);
        QCOMPARE(parse(0, Day, rollup({wrongDay})).status, Status::Held);
        auto wrongTime = steps;
        auto start = civil(Day);
        start["time"] = QJsonObject{{"hours", 1}};
        wrongTime["civilStartTime"] = start;
        QCOMPARE(parse(0, Day, rollup({wrongTime})).status, Status::Held);
        for (const auto value : {QJsonValue("invalid"), QJsonValue("-1"), QJsonValue(20)})
            QCOMPARE(parse(0, Day, rollup({bucket("steps", "countSum", value)})).status, Status::Held);
        auto wrongGroup = steps;
        wrongGroup["steps"] = "not-object";
        QCOMPARE(parse(0, Day, rollup({wrongGroup})).status, Status::Held);
    }

    void sleepAndIncompletePages() {
        const auto main = sleepRow(true, Day, "462");
        QCOMPARE(parse(2, Day, sleepRows({sleepRow(false, Day, "20"), main})).value, 462);
        QCOMPARE(parse(2, Day, sleepRows({sleepRow(false, Day, "20")})).status, Status::Missing);
        QCOMPARE(parse(2, Day, sleepRows({main, main})).status, Status::Held);
        QCOMPARE(parse(2, Day, sleepRows({sleepRow(true, Day.addDays(1), "10")})).status, Status::Held);
        for (const QByteArray &body : {QByteArray("not-json"), QByteArray("{\"nextPageToken\":\"more\"}"),
                                      QByteArray("{\"nextPageToken\":1}"), QByteArray("{\"rollupDataPoints\":1}"),
                                      QByteArray(524289, 'x')})
            QCOMPARE(parse(0, Day, {200, body}).status, Status::Held);
        QCOMPARE(parse(0, Day, {401, {}}).status, Status::Denied);
        QCOMPARE(parse(0, Day, {403, {}}).status, Status::Denied);
        QCOMPARE(parse(0, Day, {429, {}}).status, Status::Held);
        QCOMPARE(parse(99, Day, {200, "{}"}).status, Status::Held);
        QCOMPARE(parse(0, {}, {200, "{}"}).status, Status::Held);
    }

    void dailyActivityAndPagination() {
        const auto date = civil(Day).value("date");
        for (const auto &item : QList<QPair<int, QJsonObject>>{
                 {4, {{"dailyRestingHeartRate", QJsonObject{{"date", date}, {"beatsPerMinute", "61"}}}}},
                 {5, {{"dailyHeartRateVariability", QJsonObject{{"date", date}, {"averageHeartRateVariabilityMilliseconds", 43.0}}}}},
                 {11, {{"dailyRespiratoryRate", QJsonObject{{"date", date}, {"breathsPerMinute", 17.0}}}}},
                 {12, {{"dailyOxygenSaturation", QJsonObject{{"date", date}, {"averagePercentage", 98.0}}}}}}) {
            QCOMPARE(parse(item.first, Day, {200, encode({{"dataPoints", QJsonArray{item.second}}})}).status, Status::Available);
            QCOMPARE(parse(item.first, Day, {200, encode({{"dataPoints", QJsonArray{item.second, item.second}}})}).status, Status::Held);
            QCOMPARE(parse(item.first, Day.addDays(1), {200, encode({{"dataPoints", QJsonArray{item.second}}})}).status, Status::Held);
            QVERIFY(request(item.first, Day).url.path().endsWith("/dataPoints"));
        }
        auto active = bucket("activeMinutes", "activeMinutesRollupByActivityLevel", QJsonArray{
            QJsonObject{{"activityLevel", "LIGHT"}, {"activeMinutesSum", "10"}},
            QJsonObject{{"activityLevel", "MODERATE"}, {"activeMinutesSum", "20"}}});
        QCOMPARE(parse(6, Day, rollup({active})).value, 20);
        QCOMPARE(parse(8, Day, rollup({bucket("totalCalories", "kcalSum", 512.4)})).value, 512);
        const auto exercise = QJsonObject{{"exercise", QJsonObject{{"interval", QJsonObject{{"civilStartTime", civil(Day)}}}}}};
        QCOMPARE(parse(9, Day, {200, encode({{"dataPoints", QJsonArray{exercise}}})}).value, 1);
        int pages = 0;
        const auto paged = read(Day, [&](const Request &plan) {
            if (!plan.url.path().contains("/sleep/"))
                return Response{200, "{}"};
            ++pages;
            return pages == 1 ? Response{200, encode({{"dataPoints", QJsonArray{sleepRow(false, Day, "20")}}, {"nextPageToken", "second"}})}
                              : sleepRows({sleepRow(true, Day, "462")});
        });
        QCOMPARE(pages, 2);
        QCOMPARE(paged.metrics.value(2).value, 462);
        const auto loop = read(Day, [](const Request &) { return Response{200, "{\"nextPageToken\":\"loop\"}"}; });
        QCOMPARE(loop.metrics.value(2).status, Status::Held);
    }

    void sourceSpecificMetricsAndCancellation() {
        const auto date = civil(Day).value("date");
        const auto temp = QJsonObject{{"dailySleepTemperatureDerivations",
            QJsonObject{{"date", date}, {"nightlyTemperatureCelsius", 33.5}, {"baselineTemperatureCelsius", 34.0}}}};
        QCOMPARE(parse(13, Day, {200, encode({{"dataPoints", QJsonArray{temp}}})}).value, 9950);
        const auto fitness = QJsonObject{{"dailyVo2Max",
            QJsonObject{{"date", date}, {"vo2Max", 42.5}, {"estimated", true}}}};
        const auto metric = parse(15, Day, {200, encode({{"dataPoints", QJsonArray{fitness}}})});
        QCOMPARE(metric.value, 43);
        QVERIFY(metric.estimated);
        FakeManager manager;
        const auto cancelled = fetchSession(Day, "synthetic.token", manager, [] { return true; });
        QCOMPARE(manager.calls, 0);
        QCOMPARE(cancelled.metrics.value(0).status, Status::Held);
        manager.payload = rollup({bucket("steps", "countSum", "7420")}).body;
        manager.denyAt = 14;
        const auto revokedInHistory = fetchSession(Day, "synthetic.token", manager);
        QCOMPARE(manager.calls, 14);
        QCOMPARE(revokedInHistory.metrics.value(0).status, Status::Denied);
        QVERIFY(!revokedInHistory.fetchedAt.isValid());
        auto primary = sleepRow(true, Day, "462");
        auto sleep = primary.value("sleep").toObject();
        auto summary = sleep.value("summary").toObject();
        summary["stagesSummary"] = QJsonArray{QJsonObject{{"type", "LIGHT"}, {"minutes", "282"}},
                                             QJsonObject{{"type", "DEEP"}, {"minutes", "84"}}};
        sleep["summary"] = summary;
        auto interval = sleep.value("interval").toObject();
        auto start = civil(Day.addDays(-1)); start["time"] = QJsonObject{{"hours", 23}, {"minutes", 10}};
        auto end = civil(Day); end["time"] = QJsonObject{{"hours", 7}, {"minutes", 30}};
        interval["civilStartTime"] = start; interval["civilEndTime"] = end; sleep["interval"] = interval;
        primary["sleep"] = sleep;
        const auto result = read(Day, [&](const Request &plan) {
            return plan.url.path().contains("/sleep/") ? sleepRows({primary}) : Response{200, "{}"};
        });
        QVERIFY(result.descriptions.value(3).contains("LIGHT 282m"));
        QCOMPARE(result.descriptions.value(10), QString::fromUtf8("23:10 – 07:30"));
        QVERIFY(result.fetchedAt.isValid());
    }

    void sessionAndTransport() {
        QVERIFY(validToken("synthetic.token-~_"));
        QVERIFY(validToken("opaque.token+/=="));
        QVERIFY(!validToken({}));
        QVERIFY(!validToken("line\nbreak"));
        QVERIFY(!validToken(QByteArray(4097, 'x')));
        int calls = 0;
        const auto revoked = read(Day, [&](const Request &) {
            return ++calls == 2 ? Response{401, {}} : Response{200, "{}"};
        });
        QCOMPARE(calls, 2);
        for (const auto &metric : revoked.metrics)
            QCOMPARE(metric.status, Status::Denied);
        FakeManager manager;
        QVERIFY(!fetchSession(Day, {}, manager).date.isValid());
        QCOMPARE(manager.calls, 0);
        const auto result = fetchSession(Day, "synthetic.token", manager);
        QCOMPARE(manager.calls, 15);
        QCOMPARE(result.metrics.value(0).status, Status::Missing);
        manager.status = 403;
        QCOMPARE(fetchSession(Day, "synthetic.token", manager).metrics.value(1).status, Status::Denied);
        manager.status = 302;
        QCOMPARE(fetchSession(Day, "synthetic.token", manager).metrics.value(2).status, Status::Held);
        manager.status = 200;
        manager.payload = QByteArray(524289, 'x');
        QCOMPARE(fetchSession(Day, "synthetic.token", manager).metrics.value(7).status, Status::Held);
    }
};

QTEST_GUILESS_MAIN(GoogleHealthTest)
#include "google_health_test.moc"
