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
