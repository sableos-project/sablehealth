// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "GoogleHealth.h"
#include <QObject>
#include <QStringList>
#include <QVariant>
#include <QtQml/qqmlregistration.h>

class HealthModel : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool sessionActive READ sessionActive NOTIFY sessionChanged)
    Q_PROPERTY(QString sessionStatus READ sessionStatus NOTIFY sessionChanged)
    Q_PROPERTY(bool demo READ demo WRITE setDemo NOTIFY demoChanged)
    Q_PROPERTY(QVariantList dashboardSlots READ dashboardSlots NOTIFY dashboardSlotsChanged)
    Q_PROPERTY(QStringList catalog READ catalog CONSTANT)

public:
    explicit HealthModel(QObject *parent = nullptr);
    static void seedSession(GoogleHealth::Summary summary);
    bool sessionActive() const;
    QString sessionStatus() const;
    Q_INVOKABLE void clearSession();
    bool demo() const;
    void setDemo(bool enabled);
    QVariantList dashboardSlots() const;
    QStringList catalog() const;
    Q_INVOKABLE QVariantMap metric(int id, bool demoMode, bool live = true) const;
    Q_INVOKABLE QVariantList history(int series, bool demoMode) const;
    Q_INVOKABLE QVariantList sleepSegments(bool demoMode) const;
    Q_INVOKABLE bool saveWidgets(const QVariantList &selection);
    Q_INVOKABLE void resetWidgets();

signals:
    void demoChanged();
    void sessionChanged();
    void dashboardSlotsChanged();

private:
    bool m_demo = false;
    QVariantList m_widgets;
    GoogleHealth::Summary m_summary;
};
