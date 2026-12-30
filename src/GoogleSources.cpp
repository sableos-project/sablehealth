// SPDX-License-Identifier: Apache-2.0
#include "GoogleSources.h"
#include "Core.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QUrlQuery>
#include <algorithm>

namespace GoogleHealth::Sources {
namespace {
QString field(int id) { return QString::fromUtf8(sh_provider_field(id, 1)); }

QString recordName(const QJsonValue &value, int id) {
    if (!value.isString() || value.toString().size() > 300)
        return {};
    const auto name = value.toString();
    static const QRegularExpression resource(QStringLiteral(
        "^users/[A-Za-z0-9-]{1,63}/dataTypes/[a-z-]{1,64}/dataPoints/[A-Za-z0-9_-]{1,128}$"));
    return resource.match(name).hasMatch() && name.split('/').value(3) == QString::fromUtf8(sh_provider_field(id, 0))
        ? name : QString{};
}

struct Origin { QString label; bool known = false; };
Origin origin(const QJsonObject &row) {
    const auto source = row.value("dataSource").toObject();
    const auto platform = source.value("platform").toString();
    int index = -1;
    for (int i = 0; i < 8; ++i)
        if (platform == QString::fromUtf8(sh_source_text(i, 0))) index = i;
    Origin result{QString::fromUtf8(sh_source_text(index, 1)), index >= 0};
    const auto name = source.value("device").toObject().value("displayName");
    static const QRegularExpression controls(QStringLiteral("[\\p{C}]"));
    if (name.isString() && !name.toString().trimmed().isEmpty()
        && name.toString().size() <= sh_source_limit(0) && !controls.match(name.toString()).hasMatch())
        result.label += QStringLiteral(" · ") + name.toString().trimmed();
    return result;
}

bool validDay(const QJsonObject &value, int id, QDate date) {
    if (id == 2 || id == 9)
        return providerSessionTime(value.value("interval").toObject(), id == 2 ? "end" : "start").date() == date;
    return value.value("date").toObject() == QJsonObject{{"year", date.year()}, {"month", date.month()}, {"day", date.day()}};
}

bool sleepRecord(const QJsonObject &value, const QString &label, bool selected, SleepRecord &result) {
    const auto interval = value.value("interval").toObject();
    const auto start = providerSessionTime(interval, "start");
    const auto end = providerSessionTime(interval, "end");
    const auto timeline = parseSleepTimeline(value);
    if (!start.isValid() || !end.isValid() || (timeline.duration == 0 && (end <= start || start.secsTo(end) > 48 * 60 * 60)))
        return false;
    result = {label, start.time().toString("HH:mm") + " – " + end.time().toString("HH:mm"), -1, selected};
    result.timeline = timeline;
    const auto summary = value.value("summary");
    if (summary.isUndefined()) return true;
    if (!summary.isObject()) return false;
    const auto minutes = summary.toObject().value("minutesAsleep");
    if (minutes.isUndefined()) return true;
    bool ok = false;
    const auto count = minutes.isString() ? minutes.toString().toLongLong(&ok) : -1;
    result.minutes = sh_summary_value(2, double(count));
    return ok && result.minutes >= 0;
}

struct Category {
    QList<Origin> origins;
    QList<SleepRecord> sleep;
    QString selectedOrigin;
};

bool decode(int id, QDate date, const Response &response, const QJsonObject &selected, Category &result) {
    const auto doc = QJsonDocument::fromJson(response.body);
    const auto array = doc.object().value("dataPoints");
    if (!doc.isObject() || (!array.isUndefined() && !array.isArray())) return false;
    QMap<QString, QJsonObject> seen;
    for (const auto &entry : array.toArray()) {
        if (!entry.isObject()) return false;
        const auto row = entry.toObject();
        const auto value = row.value(field(id));
        if (!value.isObject() || !validDay(value.toObject(), id, date)) return false;
        const auto name = recordName(row.value("name"), id);
        if (!name.isEmpty() && seen.contains(name)) {
            if (seen.value(name) != row) return false;
            continue;
        }
        if (!name.isEmpty()) seen.insert(name, row);
        const auto source = origin(row);
        const bool linked = !name.isEmpty() && name == selected.value("dataPointName").toString()
            && value == selected.value(field(id));
        result.origins.append(source);
        if (linked) result.selectedOrigin = source.label;
        if (id == 2) {
            SleepRecord record;
            if (!sleepRecord(value.toObject(), source.label, linked, record)) return false;
            result.sleep.append(record);
        }
    }
    return true;
}

void commitCategory(Summary &summary, QMap<QString, OriginGroup> &groups, int id, const Category &category) {
    ++summary.sourceCategories;
    for (const auto &source : category.origins) {
        auto &group = groups[source.label];
        group.label = source.label;
        group.categories.insert(id);
        ++group.records;
        ++summary.sourceRecordCount;
        if (!source.known) ++summary.unknownOrigins;
    }
    summary.sleepRecords.append(category.sleep);
    if (!category.selectedOrigin.isEmpty() && hasReadings(summary.metrics.value(id)))
        summary.metrics[id].origin = category.selectedOrigin;
}
}

QMap<int, Request> plans(QDate date) {
    QMap<int, Request> result;
    for (int id = 0; id < sh_widget_count(); ++id) {
        auto plan = request(id, date);
        const auto path = plan.url.path();
        if (!plan.body.isEmpty() || !path.endsWith(":reconcile")) continue;
        plan.url.setPath(path.chopped(10));
        QUrlQuery query(plan.url);
        // Sleep listing cannot be family-filtered. The default read scope is all sources.
        query.removeAllQueryItems("dataSourceFamily");
        plan.url.setQuery(query);
        result.insert(id, plan);
    }
    return result;
}

void remember(Context &context, int id, const QJsonObject &reconciled) {
    if (!recordName(reconciled.value("dataPointName"), id).isEmpty())
        context.selected.insert(id, reconciled);
}

void read(Summary &summary, const Context &context, const Fetch &fetch) {
    summary.sourceState = SourceState::Complete;
    QMap<QString, OriginGroup> groups;
    const auto reads = plans(summary.date);
    summary.sourceExpected = reads.size();
    for (auto it = reads.cbegin(); it != reads.cend(); ++it) {
        const auto response = collectPages(it.value(), fetch, "dataPoints");
        if (response.status == 401 || response.status == 403) {
            summary.sourceState = SourceState::Denied;
            summary.sourceHttpStatus = response.status;
            return;
        }
        Category category;
        if (response.status != 200 || response.issue != Issue::None
            || !decode(it.key(), summary.date, response, context.selected.value(it.key()), category)) {
            summary.sourceState = SourceState::Partial;
            if (summary.sourceIssue == Issue::None) {
                summary.sourceIssue = response.issue != Issue::None ? response.issue
                    : response.status != 200 ? Issue::Http : Issue::InvalidResponse;
                summary.sourceHttpStatus = response.status != 200 ? response.status : 0;
            }
            continue;
        }
        commitCategory(summary, groups, it.key(), category);
    }
    summary.omittedOrigins = qMax(0, int(groups.size()) - sh_source_limit(1));
    summary.origins = groups.values().mid(0, sh_source_limit(1));
    std::stable_sort(summary.sleepRecords.begin(), summary.sleepRecords.end(), [](const SleepRecord &a, const SleepRecord &b) {
        if (a.selected != b.selected) return a.selected;
        return a.origin == b.origin ? a.schedule < b.schedule : a.origin < b.origin;
    });
    summary.omittedSleepRecords = qMax(0, int(summary.sleepRecords.size()) - sh_source_limit(2));
    summary.sleepRecords = summary.sleepRecords.mid(0, sh_source_limit(2));
}
}
