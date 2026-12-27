// SPDX-License-Identifier: Apache-2.0
#include "HealthModel.h"
#include "Core.h"
#include <utility>

namespace {
GoogleHealth::Summary pendingSummary;

QString displayValue(int id, qint64 value) {
    switch (id) {
    case 1: return QStringLiteral("%1 bpm").arg(value);
    case 2: return QStringLiteral("%1h %2m").arg(value / 60).arg(value % 60);
    case 7: return QStringLiteral("%1 mi").arg(value / 100.0, 0, 'f', 2);
    default: return QString::number(value);
    }
}
}

HealthModel::HealthModel(QObject *parent) : QObject(parent), m_summary(std::exchange(pendingSummary, {})) {
    resetWidgets();
}

void HealthModel::seedSession(GoogleHealth::Summary summary) {
    pendingSummary = std::move(summary);
}

bool HealthModel::sessionActive() const { return m_summary.date.isValid(); }

QString HealthModel::sessionStatus() const {
    if (!sessionActive())
        return QStringLiteral("Not connected · No health records");
    return QStringLiteral("Google Health · all sources · %1").arg(m_summary.date.toString(Qt::ISODate));
}

void HealthModel::clearSession() {
    if (sessionActive()) {
        m_summary = {};
        emit sessionChanged();
    }
}

bool HealthModel::demo() const { return m_demo; }

void HealthModel::setDemo(bool enabled) {
    if (m_demo != enabled) {
        m_demo = enabled;
        emit demoChanged();
    }
}

QVariantList HealthModel::dashboardSlots() const { return m_widgets; }

QStringList HealthModel::catalog() const {
    QStringList result;
    for (int id = 0; id < sh_widget_count(); ++id)
        result.append(QString::fromUtf8(sh_widget_name(id)));
    return result;
}

QVariantMap HealthModel::metric(int id, bool demoMode, bool live) const {
    QVariantMap result{
        {QStringLiteral("name"), QString::fromUtf8(sh_widget_name(id))},
        {QStringLiteral("value"), QString::fromUtf8(sh_widget_value(id, demoMode))},
        {QStringLiteral("detail"), QString::fromUtf8(sh_widget_detail(id, demoMode))},
        {QStringLiteral("graph"), sh_widget_graph(id, demoMode)},
    };
    if (demoMode || !live || !sessionActive() || !m_summary.metrics.contains(id))
        return result;
    const auto metric = m_summary.metrics.value(id);
    using GoogleHealth::Status;
    switch (metric.status) {
    case Status::Available:
        result["value"] = displayValue(id, metric.value);
        result["detail"] = id == 1 ? QStringLiteral("Daily average · Google Health")
                                    : QStringLiteral("Google Health · all sources");
        break;
    case Status::Denied: result["detail"] = QStringLiteral("Access not granted or expired"); break;
    case Status::Held: result["detail"] = QStringLiteral("Read incomplete · try again later"); break;
    case Status::Missing: result["detail"] = QStringLiteral("No record for selected day"); break;
    }
    return result;
}

QVariantList HealthModel::history(int series, bool demoMode) const {
    QVariantList result;
    for (int index = 0; index < 7; ++index) {
        const int value = sh_history_sample(series, index, demoMode);
        if (value < 0)
            return {};
        result.append(value);
    }
    return result;
}

QVariantList HealthModel::sleepSegments(bool demoMode) const {
    QVariantList result;
    for (int index = 0; index < 6; ++index) {
        const int duration = sh_sleep_segment(index, 0, demoMode);
        const int stage = sh_sleep_segment(index, 1, demoMode);
        if (duration < 0 || stage < 0)
            return {};
        result.append(QVariantMap{{QStringLiteral("duration"), duration},
                                  {QStringLiteral("stage"), stage}});
    }
    return result;
}

bool HealthModel::saveWidgets(const QVariantList &selection) {
    if (selection.size() != 4)
        return false;
    int ids[4]{};
    QVariantList normalized;
    for (int i = 0; i < 4; ++i) {
        bool valid = false;
        ids[i] = selection.at(i).toInt(&valid);
        if (!valid || selection.at(i).toDouble() != ids[i])
            return false;
        normalized.append(ids[i]);
    }
    if (!sh_selection_valid(ids[0], ids[1], ids[2], ids[3]))
        return false;
    if (normalized != m_widgets) {
        m_widgets = normalized;
        emit dashboardSlotsChanged();
    }
    return true;
}

void HealthModel::resetWidgets() {
    QVariantList defaults;
    for (int i = 0; i < 4; ++i)
        defaults.append(sh_default_widget(i));
    saveWidgets(defaults);
}
