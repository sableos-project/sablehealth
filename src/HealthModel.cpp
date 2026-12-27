// SPDX-License-Identifier: Apache-2.0
#include "HealthModel.h"
#include "Core.h"

HealthModel::HealthModel(QObject *parent) : QObject(parent) { resetWidgets(); }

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

QVariantMap HealthModel::metric(int id, bool demoMode) const {
    return {
        {QStringLiteral("name"), QString::fromUtf8(sh_widget_name(id))},
        {QStringLiteral("value"), QString::fromUtf8(sh_widget_value(id, demoMode))},
        {QStringLiteral("detail"), QString::fromUtf8(sh_widget_detail(id, demoMode))},
        {QStringLiteral("graph"), sh_widget_graph(id, demoMode)},
    };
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
