// SPDX-License-Identifier: Apache-2.0
#include "HealthModel.h"
#include "GoogleHistory.h"
#include "HealthFormat.h"
#include <QDate>

bool HealthModel::commitPreferences(const Preferences::State &state) {
    if (!Preferences::valid(state)) {
        m_preferencesStatus = QStringLiteral("Choose four different widgets and supported display styles.");
        emit preferencesChanged(); return false;
    }
    if (state.appearance == m_preferences.appearance && state.widgets == m_preferences.widgets && state.styles == m_preferences.styles && m_preferencesStatus.isEmpty())
        return true;
    if (!Preferences::save(m_preferencesFile, state)) {
        m_preferencesStatus = QStringLiteral("Layout could not be saved · Previous choices kept");
        emit preferencesChanged(); return false;
    }
    const bool changed = state.widgets != m_widgets;
    m_preferences = state; m_widgets = state.widgets; m_preferencesStatus.clear();
    if (changed) emit dashboardSlotsChanged();
    emit preferencesChanged();
    return true;
}

void HealthModel::setAppearance(const QString &appearance) {
    auto state = m_preferences; state.appearance = appearance;
    commitPreferences(state);
}

QString HealthModel::widgetAvailability(int id) const {
    if (id < 0 || id >= sh_widget_count()) return QStringLiteral("Unavailable");
    if (id == 19) return QStringLiteral("Time of the current sync");
    if (id == 14) return QStringLiteral("Illustration using rates you enter");
    if (sh_provider_kind(id) < 0) return QStringLiteral("Not provided by Google Health");
    return QStringLiteral("Shown when Google provides a record");
}

QVariantList HealthModel::rangeMetrics() const {
    QVariantList result;
    for (int i = 0; sh_range_option(0, i) >= 0; ++i) {
        const int id = sh_range_option(0, i);
        result.append(QVariantMap{{"id", id}, {"name", QString::fromUtf8(sh_widget_name(id))}});
    }
    return result;
}

int HealthModel::rangeMetricIndex() const {
    for (int i = 0; sh_range_option(0, i) >= 0; ++i)
        if (sh_range_option(0, i) == m_query.metric) return i;
    return 0;
}

void HealthModel::changeRange(GoogleHealth::HistoryQuery query) {
    if (!GoogleHealth::History::valid(query) || query == m_query) return;
    m_query = query; ++m_generation; m_cancel->store(true); m_summary.range = {};
    emit sessionChanged();
    if (!m_demo) refresh();
}

void HealthModel::openHistory() { auto query = m_query; query.enabled = true; changeRange(query); }
void HealthModel::setRangeMetric(int id) { auto query = m_query; query.metric = id; query.enabled = true; changeRange(query); }
void HealthModel::setRangeDays(int days) { auto query = m_query; query.days = days; query.enabled = true; changeRange(query); }
QString HealthModel::rangeTitle() const { return QString::fromUtf8(sh_widget_name(m_query.metric)); }
QString HealthModel::rangeUnit() const { return QString::fromUtf8(sh_range_unit(m_query.metric)); }
int HealthModel::rangePlot() const { return sh_range_plot(m_query.metric); }

namespace {
QString pointCaption(const GoogleHealth::Metric &metric) {
    using GoogleHealth::Status;
    if (metric.status == Status::Available) return QStringLiteral("Google Health · combined daily record");
    if (metric.status == Status::Multiple) return QStringLiteral("Multiple variations · origins not identified · no single graph value");
    if (metric.status == Status::Held) return GoogleHealth::issueText(metric);
    if (metric.issue != GoogleHealth::Issue::None) return GoogleHealth::issueText(metric);
    return QStringLiteral("No record for this date");
}
QVariant plotted(int id, const GoogleHealth::Metric &metric) {
    if (metric.status != GoogleHealth::Status::Available) return QVariant{};
    if (id == 7) return metric.value / 100.0;
    if (id == 13) return (metric.value - 10000) * 9.0 / 500.0;
    return double(metric.value);
}
}

QVariantList HealthModel::rangeRows() const {
    QList<GoogleHealth::HistoryPoint> points;
    if (m_demo) {
        const auto last = QDate::fromString(recordDate(), Qt::ISODate);
        for (int i = 0; i < m_query.days; ++i) {
            const auto value = sh_range_demo(m_query.metric, i);
            points.append({last.addDays(i + 1 - m_query.days), value < 0 ? GoogleHealth::Metric{}
                : GoogleHealth::Metric{GoogleHealth::Status::Available, value}});
        }
    } else {
        if (!sessionActive() || !m_query.enabled || !(m_summary.range.query == m_query)
            || m_summary.range.end.toString(Qt::ISODate) != recordDate()) return {};
        points = m_summary.range.points;
    }
    QVariantList result;
    for (const auto &point : points) {
        const auto metric = point.metric;
        const auto text = metric.status == GoogleHealth::Status::Multiple ? HealthFormat::variations(m_query.metric, metric)
            : metric.status == GoogleHealth::Status::Available ? HealthFormat::value(m_query.metric, metric.value) : QString::fromUtf8("—");
        result.append(QVariantMap{{"date", point.day.toString(Qt::ISODate)}, {"value", text},
            {"plot", plotted(m_query.metric, metric)}, {"detail", m_demo ? QStringLiteral("Demo · synthetic data only") : pointCaption(metric)}});
    }
    return result;
}

QString HealthModel::rangeStatus() const {
    if (m_demo) return QStringLiteral("Demo · synthetic data only");
    if (!sessionActive() && !connected()) return QStringLiteral("Connect Google Health to read history");
    if (m_reading) return QStringLiteral("Refreshing history · %1 days").arg(m_query.days);
    const auto &range = m_summary.range;
    if (range.query == m_query && range.issue != GoogleHealth::Issue::None)
        return (range.stale ? QStringLiteral("Previous sync · ") : QString{})
            + GoogleHealth::issueText({GoogleHealth::Status::Held, -1, false, range.issue, range.httpStatus});
    const auto rows = rangeRows();
    if (rows.isEmpty()) return QStringLiteral("Use Sync now to read this window");
    int plotted = 0;
    for (const auto &row : rows) if (!row.toMap().value("plot").isNull()) ++plotted;
    return QStringLiteral("%1 days · %2 numeric readings · %3 gaps%4").arg(m_query.days).arg(plotted)
        .arg(rows.size() - plotted).arg(range.partial ? QStringLiteral(" · Some records could not be read") : QString{});
}
