// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "GoogleHealth.h"
#include "NativeAccount.h"
#include <QFutureWatcher>
#include <QTimer>
#include <atomic>
#include <memory>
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
    Q_PROPERTY(bool busy READ busy NOTIFY sessionChanged)
    Q_PROPERTY(bool connected READ connected NOTIFY sessionChanged)
    Q_PROPERTY(bool demo READ demo WRITE setDemo NOTIFY demoChanged)
    Q_PROPERTY(QVariantList dashboardSlots READ dashboardSlots NOTIFY dashboardSlotsChanged)
    Q_PROPERTY(QStringList catalog READ catalog CONSTANT)
    Q_PROPERTY(QString defaultGoogleClientPath READ defaultGoogleClientPath CONSTANT)

public:
    using Reader = std::function<GoogleHealth::Summary(const QByteArray &, const std::shared_ptr<std::atomic_bool> &)>;
    explicit HealthModel(QObject *parent = nullptr);
    ~HealthModel() override;
    HealthModel(NativeAccount *account, Reader reader, QObject *parent = nullptr);
    static void seedSession(GoogleHealth::Summary summary);
    bool sessionActive() const;
    QString sessionStatus() const;
    Q_INVOKABLE void clearSession();
    Q_INVOKABLE void connectGoogle(const QUrl &file);
    Q_INVOKABLE void connectGooglePath(const QString &path);
    QString defaultGoogleClientPath() const;
    Q_INVOKABLE void refresh();
    Q_INVOKABLE QVariantList heartRateZones(int maximum, int resting) const;
    bool busy() const;
    bool connected() const;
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
    NativeAccount *m_account;
    Reader m_fetch;
    QFutureWatcher<GoogleHealth::Summary> m_reader;
    QTimer m_refreshTimer;
    QString m_status;
    std::shared_ptr<std::atomic_bool> m_cancel = std::make_shared<std::atomic_bool>(true);
    quint64 m_generation = 0;
    quint64 m_readGeneration = 0;
};
