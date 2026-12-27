// SPDX-License-Identifier: Apache-2.0
#include "GoogleHealth.h"
#include "Core.h"
#include <QEventLoop>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkProxy>
#include <QNetworkReply>
#include <QTimer>
#include <QSet>
#include <QUrlQuery>
#include <limits>
#include <algorithm>

namespace GoogleHealth {
namespace {
constexpr qsizetype MaxBody = 512 * 1024;
const QString Family = QStringLiteral("users/me/dataSourceFamilies/all-sources");
const QString Base = QStringLiteral("https://health.googleapis.com/v4/users/me/dataTypes/");
struct Spec { const char *type; const char *group; const char *field; };
QMap<int, Spec> specifications() {
    QMap<int, Spec> result;
    for (const auto id : {0, 1, 2, 4, 5, 6, 7, 8, 9, 11, 12, 13, 15})
        result.insert(id, {sh_provider_field(id, 0), sh_provider_field(id, 1), sh_provider_field(id, 2)});
    return result;
}
const QMap<int, Spec> Specs = specifications();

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
    const bool floating = QList<int>{1, 5, 8, 11, 12, 13, 15}.contains(id);
    const double number = floating ? value.toDouble(std::numeric_limits<double>::quiet_NaN())
                                  : value.toString().toLongLong(&ok);
    if (!floating && !ok)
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
    if (id == 6) {
        const auto levels = group.toObject().value(spec.field);
        if (levels.isUndefined())
            return {};
        if (!levels.isArray())
            return {Status::Held, -1};
        qint64 total = 0;
        QSet<QString> seen;
        for (const auto &entry : levels.toArray()) {
            const auto row = entry.toObject();
            const auto level = row.value("activityLevel").toString();
            const auto count = normalized(6, row.value("activeMinutesSum"));
            if (count.status != Status::Available || seen.contains(level)
                || !QStringList{"LIGHT", "MODERATE", "VIGOROUS"}.contains(level))
                return {Status::Held, -1};
            seen.insert(level);
            if (level != "LIGHT")
                total += count.value;
        }
        return normalized(6, QString::number(total));
    }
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

Metric daily(int id, QDate date, const QJsonArray &rows) {
    if (rows.isEmpty())
        return {};
    if (rows.size() != 1)
        return {Status::Held, -1};
    const auto spec = Specs.value(id);
    const auto row = rows.first().toObject().value(spec.group).toObject();
    if (row.value("date").toObject() != civil(date).value("date").toObject())
        return {Status::Held, -1};
    if (id == 13) {
        const auto nightly = row.value("nightlyTemperatureCelsius");
        const auto baseline = row.value("baselineTemperatureCelsius");
        if (nightly.isUndefined() || baseline.isUndefined())
            return {};
        if (!nightly.isDouble() || !baseline.isDouble())
            return {Status::Held, -1};
        return normalized(13, nightly.toDouble() - baseline.toDouble());
    }
    auto result = normalized(id, row.value(spec.field));
    result.estimated = row.value("estimated").toBool();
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
    const int kind = sh_provider_kind(id);
    if (kind != 0) {
        QUrl url(kind == 2 ? path.chopped(1) : path + "reconcile");
        QUrlQuery query;
        query.addQueryItem("dataSourceFamily", Family);
        query.addQueryItem("pageSize", kind == 2 ? "10" : "25");
        auto field = QString::fromLatin1(Specs.value(id).type).replace('-', '_');
        field += kind == 2 ? ".date" : id == 2 ? ".interval.civil_end_time" : ".interval.civil_start_time";
        query.addQueryItem("filter", QStringLiteral("%1 >= \"%2\" AND %1 < \"%3\"")
                           .arg(field, date.toString(Qt::ISODate), date.addDays(1).toString(Qt::ISODate)));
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
    const auto key = sh_provider_kind(id) == 0 ? "rollupDataPoints" : "dataPoints";
    const auto rows = object.value(key);
    if (!rows.isUndefined() && !rows.isArray())
        return {Status::Held, -1};
    if (id == 2)
        return sleep(date, rows.toArray());
    if (id == 9) {
        for (const auto &row : rows.toArray()) {
            if (!sameDay(row.toObject().value("exercise").toObject().value("interval").toObject().value("civilStartTime"), date))
                return {Status::Held, -1};
        }
        return rows.toArray().isEmpty() ? Metric{} : normalized(9, QString::number(rows.toArray().size()));
    }
    return sh_provider_kind(id) == 2 ? daily(id, date, rows.toArray()) : rollup(id, date, rows.toArray());
}

Summary read(QDate date, const Fetch &fetch) {
    Summary result{date, {}};
    for (const auto id : Specs.keys()) {
        auto plan = request(id, date);
        auto response = fetch(plan);
        QJsonArray combined;
        QSet<QString> seenTokens;
        const auto key = sh_provider_kind(id) == 0 ? "rollupDataPoints" : "dataPoints";
        for (int page = 0; page < 8 && response.status == 200; ++page) {
            auto object = QJsonDocument::fromJson(response.body).object();
            const auto next = object.value("nextPageToken");
            const auto rows = object.value(key);
            if (!object.isEmpty() && (rows.isUndefined() || rows.isArray())) {
                for (const auto &row : rows.toArray())
                    combined.append(row);
            } else {
                break;
            }
            if (combined.size() > 200 || (!next.isUndefined() && !next.isString())) {
                response.status = 0;
                break;
            }
            const auto token = next.toString();
            if (token.isEmpty()) {
                response.body = QJsonDocument(QJsonObject{{key, combined}}).toJson(QJsonDocument::Compact);
                break;
            }
            if (token.size() > 2048 || seenTokens.contains(token) || page == 7)
                break;
            seenTokens.insert(token);
            if (plan.body.isEmpty()) {
                QUrlQuery query(plan.url);
                query.removeAllQueryItems("pageToken");
                query.addQueryItem("pageToken", token);
                plan.url.setQuery(query);
            } else {
                auto body = QJsonDocument::fromJson(plan.body).object();
                body["pageToken"] = token;
                plan.body = QJsonDocument(body).toJson(QJsonDocument::Compact);
            }
            response = fetch(plan);
        }
        if (response.status == 401) {
            result.metrics.clear();
            for (const auto key : Specs.keys())
                result.metrics.insert(key, {Status::Denied, -1});
            break;
        }
        result.metrics.insert(id, parse(id, date, response));
        if (id == 2 && result.metrics.value(id).status == Status::Available) {
            const auto rows = QJsonDocument::fromJson(response.body).object().value("dataPoints").toArray();
            for (const auto &row : rows) {
                const auto item = row.toObject().value("sleep").toObject();
                if (!item.value("metadata").toObject().value("mainSleep").toBool())
                    continue;
                QStringList stages;
                QSet<QString> stageTypes;
                bool validStages = true;
                for (const auto &entry : item.value("summary").toObject().value("stagesSummary").toArray()) {
                    const auto stage = entry.toObject();
                    const auto kind = stage.value("type").toString();
                    const auto minutes = normalized(2, stage.value("minutes"));
                    if (!QStringList{"AWAKE", "LIGHT", "DEEP", "REM", "ASLEEP", "RESTLESS"}.contains(kind)
                        || minutes.status != Status::Available || stageTypes.contains(kind)) {
                        validStages = false;
                        break;
                    }
                    stageTypes.insert(kind);
                    stages.append(kind + " " + QString::number(minutes.value) + "m");
                }
                if (validStages && !stages.isEmpty())
                    result.descriptions.insert(3, stages.join(QStringLiteral(" · ")));
                const auto interval = item.value("interval").toObject();
                const auto start = interval.value("civilStartTime").toObject().value("time");
                const auto end = interval.value("civilEndTime").toObject().value("time");
                auto time = [](const QJsonValue &input) {
                    if (!input.isObject())
                        return QString{};
                    const auto value = input.toObject();
                    const int hours = value.value("hours").toInt(0);
                    const int minutes = value.value("minutes").toInt(0);
                    return hours >= 0 && hours < 24 && minutes >= 0 && minutes < 60
                        ? QStringLiteral("%1:%2").arg(hours, 2, 10, QLatin1Char('0')).arg(minutes, 2, 10, QLatin1Char('0')) : QString{};
                };
                if (!time(start).isEmpty() && !time(end).isEmpty())
                    result.descriptions.insert(10, time(start) + " – " + time(end));
            }
        }
    }
    for (const auto &metric : result.metrics) {
        if (metric.status == Status::Available) {
            result.fetchedAt = QDateTime::currentDateTimeUtc();
            break;
        }
    }
    return result;
}

bool validToken(const QByteArray &token) {
    if (token.isEmpty() || token.size() > 4096)
        return false;
    return std::all_of(token.begin(), token.end(), [](char ch) {
        return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
               (ch >= '0' && ch <= '9') || ch == '-' || ch == '_' || ch == '.' || ch == '~' || ch == '+' || ch == '/' || ch == '=';
    });
}

Summary fetchSession(QDate date, const QByteArray &token) {
    return fetchSession(date, token, std::function<bool()>{});
}

Summary fetchSession(QDate date, const QByteArray &token, const std::function<bool()> &cancelled) {
    QNetworkAccessManager manager;
    manager.setProxy(QNetworkProxy::NoProxy);
    return fetchSession(date, token, manager, cancelled);
}

Summary fetchSession(QDate date, const QByteArray &token, QNetworkAccessManager &manager, const std::function<bool()> &cancelled) {
    if (!validToken(token) || !date.isValid())
        return {};
    QElapsedTimer budget;
    budget.start();
    const auto fetch = [&](const Request &plan) {
        return (cancelled && cancelled()) || budget.elapsed() >= 45000 ? Response{} : send(manager, plan, token);
    };
    auto result = read(date, fetch);
    if (result.metrics.value(0).status == Status::Denied)
        return result;
    for (const auto id : {0, 4}) {
        QList<qint64> values;
        for (int day = 6; day >= 0; --day) {
            const auto target = date.addDays(-day);
            const auto metric = day == 0 ? result.metrics.value(id) : parse(id, target, fetch(request(id, target)));
            if (metric.status == Status::Denied) {
                for (auto &entry : result.metrics)
                    entry = {Status::Denied, -1};
                result.history.clear();
                result.descriptions.clear();
                result.fetchedAt = {};
                return result;
            }
            if (metric.status != Status::Available) {
                values.clear();
                break;
            }
            values.append(metric.value);
        }
        if (values.size() == 7)
            result.history.insert(id == 0 ? 0 : 1, values);
    }
    return result;
}
} // namespace GoogleHealth
