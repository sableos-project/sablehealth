// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QJsonObject>
#include <QMap>
#include <QList>
#include <QString>
#include <QUrl>
#include <functional>

class QNetworkAccessManager;

namespace GoogleHealth {
enum class Status { Missing, Available, Held, Denied };
struct Metric {
    Status status = Status::Missing;
    qint64 value = -1;
    bool estimated = false;
};
struct Summary {
    QDate date;
    QMap<int, Metric> metrics;
    QMap<int, QString> descriptions;
    QMap<int, QList<qint64>> history;
    QDateTime fetchedAt;
};
struct Request {
    QUrl url;
    QByteArray body; // Empty means GET; nonempty is the documented read-only dailyRollUp POST.
};
struct Response {
    int status = 0;
    QByteArray body;
};
using Fetch = std::function<Response(const Request &)>;
Request request(int id, QDate date);
Metric parse(int id, QDate date, const Response &response);
Summary read(QDate date, const Fetch &fetch);
Summary fetchSession(QDate date, const QByteArray &token);
Summary fetchSession(QDate date, const QByteArray &token, const std::function<bool()> &cancelled);
Summary fetchSession(QDate date, const QByteArray &token, QNetworkAccessManager &manager, const std::function<bool()> &cancelled = {});
bool validToken(const QByteArray &token);
}
