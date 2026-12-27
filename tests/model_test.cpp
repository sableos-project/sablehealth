// SPDX-License-Identifier: Apache-2.0
#include "HealthModel.h"
#include <QtTest>

class ModelTest final : public QObject {
    Q_OBJECT

private slots:
    void defaultsAndPrivacy() {
        HealthModel model;
        QCOMPARE(model.catalog().size(), 20);
        QCOMPARE(model.dashboardSlots(), QVariantList({0, 1, 3, 5}));
        QVERIFY(!model.demo());
        for (int i = 0; i < model.catalog().size(); ++i) {
            const auto metric = model.metric(i, false);
            QCOMPARE(metric.value("value").toString(), QString::fromUtf8("—"));
            QCOMPARE(metric.value("graph").toInt(), 0);
        }
        QVERIFY(model.history(0, false).isEmpty());
        QVERIFY(model.sleepSegments(false).isEmpty());
    }

    void invalidInputsAndSignals() {
        HealthModel model;
        QSignalSpy selectionChanged(&model, &HealthModel::dashboardSlotsChanged);
        QVERIFY(model.saveWidgets({0, 1, 3, 5}));
        QCOMPARE(selectionChanged.count(), 0);
        QVERIFY(model.saveWidgets({4, 5, 6, 7}));
        QCOMPARE(selectionChanged.count(), 1);
        QVERIFY(model.saveWidgets({4, 5, 6, 7}));
        QCOMPARE(selectionChanged.count(), 1);
        QVERIFY(!model.saveWidgets({QVariant(), 1, 2, 3}));
        QVERIFY(!model.saveWidgets({QStringLiteral("not-a-widget"), 1, 2, 3}));
        QVERIFY(!model.saveWidgets({-1, 1, 2, 3}));
        QCOMPARE(selectionChanged.count(), 1);
        QCOMPARE(model.dashboardSlots(), QVariantList({4, 5, 6, 7}));
        QVERIFY(model.history(-1, true).isEmpty());
        QVERIFY(model.history(2, true).isEmpty());
        QCOMPARE(model.history(1, true).size(), 7);
        QCOMPARE(model.metric(-1, true).value("name").toString(), QStringLiteral("Unavailable"));
        QCOMPARE(model.metric(20, true).value("detail").toString(), QStringLiteral("Unknown widget"));
        QCOMPARE(model.metric(9, true).value("value").toString(), QString::fromUtf8("—"));
        model.resetWidgets();
        QCOMPARE(selectionChanged.count(), 2);
        model.resetWidgets();
        QCOMPARE(selectionChanged.count(), 2);
        model.setDemo(false);
        QVERIFY(!model.demo());
    }

    void selectedWidgetsAndDemo() {
        HealthModel model;
        QVERIFY(model.saveWidgets({19, 3, 4, 0}));
        QVERIFY(!model.saveWidgets({0, 0, 1, 2}));
        QVERIFY(!model.saveWidgets({0, 1, 2, 20}));
        QVERIFY(!model.saveWidgets({0, 1, 2}));
        QVERIFY(!model.saveWidgets({0, 1, 2, 3.5}));
        QCOMPARE(model.dashboardSlots(), QVariantList({19, 3, 4, 0}));
        model.resetWidgets();
        QCOMPARE(model.dashboardSlots(), QVariantList({0, 1, 3, 5}));
        QSignalSpy changed(&model, &HealthModel::demoChanged);
        model.setDemo(true);
        model.setDemo(true);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(model.metric(0, true).value("value").toString(), QStringLiteral("7,420"));
        QCOMPARE(model.history(0, true).size(), 7);
        QCOMPARE(model.sleepSegments(true).size(), 6);
        model.setDemo(false);
        QVERIFY(model.history(0, model.demo()).isEmpty());
    }
};

QTEST_GUILESS_MAIN(ModelTest)
#include "model_test.moc"
