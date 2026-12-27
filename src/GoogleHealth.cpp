// SPDX-License-Identifier: Apache-2.0
#include "GoogleHealth.h"
#include "Core.h"
#include <QEventLoop>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkProxy>
#include <QNetworkReply>
#include <QTimer>
#include <QUrlQuery>
#include <limits>
#include <algorithm>

namespace GoogleHealth {
namespace {
constexpr qsizetype MaxBody = 512 * 1024;
const QString Family = QStringLiteral("users/me/dataSourceFamilies/all-sources");
const QString Base = QStringLiteral("https://health.googleapis.com/v4/users/me/dataTypes/");
struct Spec { const char *type; const char *group; const char *field; };
const QMap<int, Spec> Specs{
    {0, {"steps", "steps", "countSum"}},
    {1, {"heart-rate", "heartRate", "beatsPerMinuteAvg"}},
    {2, {"sleep", "sleep", "minutesAsleep"}},
    {7, {"distance", "distance", "millimetersSum"}},
};

QJsonObject civil(QDate date) {
    return {{"date", QJsonObject{{"year", date.year()}, {"month", date.month()}, {"day", date.day()}}},
            {"time", QJsonObject{}}};
}

bool sameDay(const QJsonValue &value, QDate date) {
    return value.toObject().value("date").toObject() == civil(date).value("date").toObject();
}

bool midnight(const QJsonValue &value, QDate date) {
    if (!sameDay(value, date))
        return false;
    const auto time = value.toObject().value("time");
    if (!time.isUndefined() && !time.isObject())
        return false;
    const auto fields = time.toObject();
    for (const auto &field : fields) {
        if (!field.isDouble() || field.toDouble() != 0)
            return false;
    }
    return true;
}

Metric normalized(int id, const QJsonValue &value) {
    if (value.isUndefined())
        return {};
    bool ok = false;
    const double number = id == 1 ? value.toDouble(std::numeric_limits<double>::quiet_NaN())
                                  : value.toString().toLongLong(&ok);
    if (id != 1 && !ok)
        return {Status::Held, -1};
    const auto parsed = sh_summary_value(id, number);
    return parsed < 0 ? Metric{Status::Held, -1} : Metric{Status::Available, parsed};
}

Metric rollup(int id, QDate date, const QJsonArray &rows) {
    if (rows.isEmpty())
        return {};
    const auto row = rows.first().toObject();
    if (rows.size() != 1 || !midnight(row.value("civilStartTime"), date)
        || !midnight(row.value("civilEndTime"), date.addDays(1)))
        return {Status::Held, -1};
    const auto spec = Specs.value(id);
    const auto group = row.value(spec.group);
    if (!group.isUndefined() && !group.isObject())
        return {Status::Held, -1};
    return normalized(id, group.toObject().value(spec.field));
}

Metric sleep(QDate date, const QJsonArray &rows) {
    Metric result;
    bool found = false;
    for (const auto &row : rows) {
        const auto item = row.toObject().value("sleep").toObject();
        if (!sameDay(item.value("interval").toObject().value("civilEndTime"), date))
            return {Status::Held, -1};
        if (!item.value("metadata").toObject().value("mainSleep").toBool())
            continue;
        if (found)
            return {Status::Held, -1};
        found = true;
        result = normalized(2, item.value("summary").toObject().value("minutesAsleep"));
    }
    return result;
}

Response send(QNetworkAccessManager &manager, const Request &plan, const QByteArray &token) {
    QNetworkRequest req(plan.url);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    req.setRawHeader("Authorization", "Bearer " + token);
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    auto *reply = plan.body.isEmpty() ? manager.get(req) : manager.post(req, plan.body);
    reply->setReadBufferSize(MaxBody + 1);
    QEventLoop loop;
    QTimer deadline;
    deadline.setSingleShot(true);
    QByteArray body;
    QObject::connect(reply, &QNetworkReply::readyRead, &loop, [&] {
        body += reply->readAll();
        if (body.size() > MaxBody)
            reply->abort();
    });
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QObject::connect(&deadline, &QTimer::timeout, reply, &QNetworkReply::abort);
    deadline.start(8000);
    if (!reply->isFinished())
        loop.exec();
    body += reply->readAll();
    const auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const bool complete = reply->error() == QNetworkReply::NoError && body.size() <= MaxBody;
    reply->deleteLater();
    return {complete || status == 401 || status == 403 ? status : 0, complete ? body : QByteArray{}};
}
} // namespace

Request request(int id, QDate date) {
    if (!Specs.contains(id) || !date.isValid())
        return {};
    const auto path = Base + QString::fromLatin1(Specs.value(id).type) + "/dataPoints:";
    if (id == 2) {
        QUrl url(path + "reconcile");
        QUrlQuery query;
        query.addQueryItem("dataSourceFamily", Family);
        query.addQueryItem("pageSize", "25");
        query.addQueryItem("filter", QStringLiteral("sleep.interval.civil_end_time >= \"%1\" AND sleep.interval.civil_end_time < \"%2\"")
                           .arg(date.toString(Qt::ISODate), date.addDays(1).toString(Qt::ISODate)));
        url.setQuery(query);
        return {url, {}};
    }
    const QJsonObject range{{"start", civil(date)}, {"end", civil(date.addDays(1))}};
    const QJsonObject body{{"range", range}, {"windowSizeDays", 1}, {"pageSize", 1}, {"dataSourceFamily", Family}};
    return {QUrl(path + "dailyRollUp"), QJsonDocument(body).toJson(QJsonDocument::Compact)};
}

Metric parse(int id, QDate date, const Response &response) {
    if (response.status == 401 || response.status == 403)
        return {Status::Denied, -1};
    if (response.status != 200 || response.body.size() > MaxBody || !Specs.contains(id) || !date.isValid())
        return {Status::Held, -1};
    const auto doc = QJsonDocument::fromJson(response.body);
    if (!doc.isObject())
        return {Status::Held, -1};
    const auto object = doc.object();
    const auto token = object.value("nextPageToken");
    if (!token.isUndefined() && (!token.isString() || !token.toString().isEmpty()))
        return {Status::Held, -1}; // Never present partial pages as complete.
    const auto key = id == 2 ? "dataPoints" : "rollupDataPoints";
    const auto rows = object.value(key);
    if (!rows.isUndefined() && !rows.isArray())
        return {Status::Held, -1};
    return id == 2 ? sleep(date, rows.toArray()) : rollup(id, date, rows.toArray());
}

Summary read(QDate date, const Fetch &fetch) {
    Summary result{date, {}};
    for (const auto id : Specs.keys()) {
        const auto response = fetch(request(id, date));
        if (response.status == 401) {
            result.metrics.clear();
            for (const auto key : Specs.keys())
                result.metrics.insert(key, {Status::Denied, -1});
            break;
        }
        result.metrics.insert(id, parse(id, date, response));
    }
    return result;
}

bool validToken(const QByteArray &token) {
    if (token.isEmpty() || token.size() > 4096)
        return false;
    return std::all_of(token.begin(), token.end(), [](char ch) {
        return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
               (ch >= '0' && ch <= '9') || ch == '-' || ch == '_' || ch == '.' || ch == '~';
    });
}

Summary fetchSession(QDate date, const QByteArray &token) {
    QNetworkAccessManager manager;
    manager.setProxy(QNetworkProxy::NoProxy);
    return fetchSession(date, token, manager);
}

Summary fetchSession(QDate date, const QByteArray &token, QNetworkAccessManager &manager) {
    if (!validToken(token) || !date.isValid())
        return {};
    return read(date, [&](const Request &plan) { return send(manager, plan, token); });
}
} // namespace GoogleHealth
