// SPDX-License-Identifier: Apache-2.0
#include "HealthModel.h"
#include "LiveFixtures.h"
#include "GoogleHistory.h"
#include "HealthFormat.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QtTest>
#include "AccountHarness.h"
#include <QSemaphore>
#include <QThread>
#include <QDir>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QFile>
using namespace NativeTest;

class ModelTest final : public QObject {
    Q_OBJECT

private slots:
    void init() { QFile::remove(Preferences::path()); }
    void uiPreferencesSurviveRestartWithoutHealthState() {
        {
            HealthModel model;
            model.setAppearance("Dark");
            QVERIFY(model.saveLayout({3, 0, 5, 1}, {1, 1, 0, 0}));
            QVERIFY(!model.saveLayout({3, 0, 5, 1}, {1, 1, 1, 0}));
            model.setRecordDayOffset(30);
        }
        HealthModel restored;
        QCOMPARE(restored.appearance(), QStringLiteral("Dark"));
        QCOMPARE(restored.dashboardSlots(), QVariantList({3, 0, 5, 1}));
        QCOMPARE(restored.dashboardStyles(), QVariantList({1, 1, 0, 0}));
        QVERIFY(!restored.connected() && !restored.sessionActive());
        QCOMPARE(restored.recordDayOffset(), 0);
        QVERIFY(restored.rangeRows().isEmpty());
        restored.resetWidgets();
        QCOMPARE(restored.dashboardStyles(), QVariantList({1, 0, 1, 0}));
        QCOMPARE(restored.appearance(), QStringLiteral("Dark"));
    }

    void corruptPreferencesCanBeRepairedAndSaveFailureKeepsChoices() {
        const auto path = Preferences::path();
        QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
        QFile file(path); QVERIFY(file.open(QIODevice::WriteOnly)); file.write("bad json"); file.close();
        HealthModel model;
        QVERIFY(!model.preferencesStatus().isEmpty());
        QVERIFY(model.saveLayout({0, 1, 3, 5}, {1, 0, 1, 0}));
        QVERIFY(model.preferencesStatus().isEmpty());
        QVERIFY(Preferences::load(path).status.isEmpty());
        QVERIFY(QFile::remove(path)); QVERIFY(QDir().mkdir(path));
        model.setAppearance("Dark");
        QCOMPARE(model.appearance(), QStringLiteral("System"));
        QVERIFY(model.preferencesStatus().contains("could not be saved"));
        QVERIFY(QDir().rmdir(path));
    }

    void historyGapsUnitsAndSelectionNeverMixWindows() {
        using GoogleHealth::Status;
        GoogleHealth::Summary summary{QDate::currentDate(), {{0, {Status::Available, 1}}}};
        summary.range.query = {7, 7, true}; summary.range.end = summary.date;
        summary.range.points = {{summary.date.addDays(-2), {Status::Available, 0}},
            {summary.date.addDays(-1), {}}, {summary.date, {Status::Available, 125}}};
        HealthModel::seedSession(summary); HealthModel model;
        QCOMPARE(model.rangeMetric(), 7); QCOMPARE(model.rangeMetricIndex(), 6);
        QCOMPARE(model.rangeMetrics().size(), 13);
        QCOMPARE(model.rangeRows().size(), 3);
        QCOMPARE(model.rangeRows()[0].toMap().value("plot").toDouble(), 0.0);
        QVERIFY(model.rangeRows()[1].toMap().value("plot").isNull());
        QCOMPARE(model.rangeRows()[2].toMap().value("plot").toDouble(), 1.25);
        QCOMPARE(model.rangeRows()[2].toMap().value("value").toString(), QStringLiteral("1.25 mi"));
        QVERIFY(model.rangeStatus().contains("1 gaps"));
        model.setRangeDays(8); model.setRangeMetric(3); QCOMPARE(model.rangeDays(), 7); QCOMPARE(model.rangeMetric(), 7);
        model.setRangeDays(30); QVERIFY(model.rangeRows().isEmpty());
        model.setRangeDays(90); QVERIFY(model.rangeRows().isEmpty());
        model.setRangeMetric(13); QVERIFY(model.rangeRows().isEmpty());
        QCOMPARE(model.rangePlot(), 1); QVERIFY(model.rangeUnit().contains("F"));
        QVERIFY(model.rangeRows().isEmpty());
        model.clearSession(); QVERIFY(model.rangeRows().isEmpty());
        summary.range.query = {13, 7, true}; summary.range.points = {{summary.date, {Status::Available, 9950}}};
        HealthModel::seedSession(summary); HealthModel temperature;
        QCOMPARE(temperature.rangeRows().first().toMap().value("plot").toDouble(), -0.9);
        summary.range.points[0].metric.status = Status::Multiple;
        summary.range.points[0].metric.readings = {9950, 10025};
        HealthModel::seedSession(summary); HealthModel multiple;
        QVERIFY(multiple.rangeRows().first().toMap().value("plot").isNull());
        QVERIFY(multiple.rangeRows().first().toMap().value("value").toString().contains("0.45"));
        multiple.setRecordDayOffset(1); QVERIFY(multiple.rangeRows().isEmpty());
        QVERIFY(!multiple.widgetAvailability(14).isEmpty());
        QVERIFY(!multiple.widgetAvailability(18).isEmpty());
        QVERIFY(!multiple.widgetAvailability(19).isEmpty());
    }

    void reportedSleepTotalsAreProportionsNotInventedTimeline() {
        using GoogleHealth::Status;
        GoogleHealth::Summary summary{QDate::currentDate(), {{2, {Status::Available, 420}}}};
        summary.descriptions[3] = "Light 5h · Deep 1h · REM 1h";
        summary.stageTotals = {{"LIGHT", 300}, {"DEEP", 60}, {"REM", 60}, {"AWAKE", 20}};
        HealthModel::seedSession(summary); HealthModel model;
        QCOMPARE(model.sleepSegments().size(), 4);
        QCOMPARE(model.sleepSegments().first().toMap().value("total").toLongLong(), qint64(440));
        QCOMPARE(model.metric(3).value("graph").toInt(), 2);
        summary.stageTotals["ASLEEP"] = 420;
        HealthModel::seedSession(summary); HealthModel general;
        QVERIFY(general.sleepSegments().isEmpty());
        QCOMPARE(general.metric(3).value("graph").toInt(), 0);
        model.clearSession(); QVERIFY(model.sleepSegments().isEmpty());
    }

    void sleepTimelineAndStepGoalPreferences() {
        auto summary = liveFixture();
        summary.primaryTimeline = timelineFixture();
        summary.sleepRecords = {{"Synthetic", "23:00 – 04:00", 240, true, summary.primaryTimeline},
                                {"Other", "01:00 – 02:00", 60, false}};
        HealthModel::seedSession(summary); HealthModel model;
        QCOMPARE(model.stepGoal(), 0);
        QCOMPARE(model.stepProgress(), -1.0);
        model.setStepGoal(4000); QCOMPARE(model.stepGoal(), 4000);
        QCOMPARE(model.stepProgress(), 0.3);
        model.setStepGoal(7); QCOMPARE(model.stepGoal(), 4000);
        const auto graph = model.sleepTimeline();
        QVERIFY(graph.value("gap").toBool());
        QCOMPARE(graph.value("periods").toList().size(), 5);
        QVERIFY(!model.sleepTimeline(0).isEmpty());
        QVERIFY(model.sleepTimeline(1).isEmpty());
        QVERIFY(model.sleepTimeline(8).isEmpty());
        double sum = 0;
        for (const auto &piece : graph.value("totals").toList()) sum += piece.toMap().value("fraction").toDouble();
        QVERIFY(qAbs(sum - 1.0) < 0.00001);
        model.setRecordDayOffset(1); QVERIFY(model.sleepTimeline().isEmpty());
        QVERIFY(model.sleepTimeline(0).isEmpty());
        QCOMPARE(model.stepProgress(), -1.0);
        HealthModel restarted; QCOMPARE(restarted.stepGoal(), 4000);
        QVERIFY(!restarted.sessionActive());
        restarted.setStepGoal(0); QCOMPARE(restarted.stepGoal(), 0);
    }

    void defaultsAndPrivacy() {
        HealthModel model;
        QCOMPARE(model.catalog().size(), 20);
        QCOMPARE(model.dashboardSlots(), QVariantList({0, 1, 3, 5}));
        QVERIFY(model.metaObject()->indexOfProperty("demo") < 0);
        for (int i = 0; i < model.catalog().size(); ++i) {
            const auto metric = model.metric(i);
            QCOMPARE(metric.value("value").toString(), QString::fromUtf8("—"));
            QCOMPARE(metric.value("graph").toInt(), 0);
        }
        QVERIFY(model.history(0).isEmpty());
        QVERIFY(model.sleepSegments().isEmpty());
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
        QVERIFY(model.history(-1).isEmpty());
        QVERIFY(model.history(2).isEmpty());
        QVERIFY(model.history(1).isEmpty());
        QCOMPARE(model.metric(-1).value("name").toString(), QStringLiteral("Unavailable"));
        QCOMPARE(model.metric(20).value("detail").toString(), QStringLiteral("Unknown widget"));
        QCOMPARE(model.metric(9).value("value").toString(), QString::fromUtf8("—"));
        model.resetWidgets();
        QCOMPARE(selectionChanged.count(), 2);
        model.resetWidgets();
        QCOMPARE(selectionChanged.count(), 2);
        QVERIFY(model.metaObject()->indexOfProperty("demo") < 0);
    }

    void liveSummaryAndClear() {
        using GoogleHealth::Status;
        HealthModel::seedSession({QDate(2026, 12, 25), {
            {0, {Status::Available, 0}}, {1, {Status::Available, 74}},
            {2, {Status::Available, 462}}, {7, {Status::Available, 100}},
            {4, {Status::Held, -1}}, {5, {Status::Denied, -1}}, {6, {Status::Missing, -1}}
        }});
        HealthModel model;
        QVERIFY(model.sessionActive());
        QVERIFY(model.sessionStatus().contains("2026-12-25"));
        QCOMPARE(model.metric(0).value("value").toString(), QStringLiteral("0"));
        QCOMPARE(model.metric(1).value("value").toString(), QStringLiteral("74 bpm"));
        QCOMPARE(model.metric(2).value("value").toString(), QStringLiteral("7h 42m"));
        QCOMPARE(model.metric(7).value("value").toString(), QStringLiteral("1.00 mi"));
        for (int id : {4, 5, 6})
            QCOMPARE(model.metric(id).value("value").toString(), QString::fromUtf8("—"));
        QVERIFY(model.metric(4).value("detail").toString().contains("incomplete"));
        QVERIFY(model.metric(5).value("detail").toString().contains("Access"));
        QVERIFY(model.metric(6).value("detail").toString().contains("No record"));
        QCOMPARE(model.metric(0, false).value("value").toString(), QString::fromUtf8("—"));
        QSignalSpy changed(&model, &HealthModel::sessionChanged);
        QSignalSpy recordsChanged(&model, &HealthModel::dataChanged);
        model.clearSession();
        QCOMPARE(changed.count(), 1);
        QCOMPARE(recordsChanged.count(), 1);
        model.clearSession();
        QCOMPARE(changed.count(), 1);
        QCOMPARE(recordsChanged.count(), 1);
        QVERIFY(!model.sessionActive());
        QVERIFY(model.sessionStatus().contains("Not connected"));
        QCOMPARE(model.metric(0).value("value").toString(), QString::fromUtf8("—"));
    }

    void nativeControlsAndLegacyAnalytics() {
        HealthModel model;
        QVERIFY(!model.connected());
        QVERIFY(!model.busy());
        model.refresh();
        model.connectGoogle(QUrl("https://example.invalid/client"));
        QVERIFY(!model.connected());
        QVERIFY(model.sessionStatus().contains("client"));
        QCOMPARE(model.heartRateZones(200, 60).size(), 5);
        QCOMPARE(model.heartRateZones(200, 60).first().toMap().value("lower").toDouble(), 130.0);
        QVERIFY(model.heartRateZones(0, 0).isEmpty());
        QVERIFY(model.heartRateZones(180, 180).isEmpty());
        model.clearSession();
    }

    void clientFilePaths() {
        Manager manager;
        QUrl auth;
        TestAccount account(&manager, [&](const QUrl &url) { auth = url; return true; });
        HealthModel model(&account, [](QDate, const QByteArray &, const std::shared_ptr<std::atomic_bool> &) {
            return GoogleHealth::Summary{};
        });
        QCOMPARE(model.defaultGoogleClientPath(),
                 QDir(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation))
                     .filePath("SableHealth/google-health-desktop.json"));
        for (const auto &path : {"", "relative.json", "https://example.invalid/client.json"}) {
            model.connectGooglePath(QString::fromLatin1(path));
            QVERIFY(!model.busy());
            QVERIFY(!model.connected());
            QVERIFY(model.sessionStatus().contains("client"));
            QVERIFY(auth.isEmpty());
        }
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        for (const auto &path : {directory.path(), directory.filePath("missing.json")}) {
            model.connectGooglePath(path);
            QVERIFY(!model.busy());
            QVERIFY(auth.isEmpty());
        }
        const auto path = directory.filePath("synthetic client.json");
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("{\"installed\":{\"client_id\":\"synthetic.apps.googleusercontent.com\"}}");
        file.close();
        model.connectGooglePath(path);
        QTRY_VERIFY(!auth.isEmpty());
        QVERIFY(model.busy());
        model.clearSession();
        QVERIFY(!model.busy());
    }

    void unlinkedAccountDoesNotReadHealthData() {
        Manager manager;
        manager.identityStatus = 400;
        manager.identity = "{\"error\":{\"details\":[{\"reason\":\"ACCOUNT_NOT_LINKED\"}]}}";
        QUrl auth;
        TestAccount account(&manager, [&](const QUrl &url) { auth = url; return true; });
        int reads = 0;
        HealthModel model(&account, [&](QDate, const QByteArray &, const std::shared_ptr<std::atomic_bool> &) {
            ++reads;
            return GoogleHealth::Summary{};
        });
        QTemporaryFile client;
        QVERIFY(client.open());
        client.write("{\"installed\":{\"client_id\":\"synthetic.apps.googleusercontent.com\"}}");
        client.flush();
        auth.clear(); model.connectGoogle(QUrl::fromLocalFile(client.fileName())); QTRY_VERIFY(auth.isValid());
        QVERIFY(model.metaObject()->indexOfProperty("demo") < 0);
        callback(auth, "code=synthetic");
        QTRY_VERIFY(!model.busy());
        QVERIFY(!model.connected());
        QVERIFY(!model.sessionActive());
        QVERIFY(model.sessionStatus().contains("Link this personal account"));
        QCOMPARE(reads, 0);
    }

    void noHealthReadsDuringIdentityRetry_data() {
        QTest::addColumn<bool>("hardTimeout");
        QTest::newRow("temporary-http") << false;
        QTest::newRow("identity-deadline") << true;
    }

    void noHealthReadsDuringIdentityRetry() {
        QFETCH(bool, hardTimeout);
        Manager manager;
        if (hardTimeout) manager.identityDelay = 10000;
        else manager.identityStatuses = {503, 200};
        QUrl auth;
        TestAccount account(&manager, [&](const QUrl &value) { auth = value; return true; });
        std::atomic_int reads{0};
        HealthModel model(&account, [&](QDate date, const QByteArray &, const std::shared_ptr<std::atomic_bool> &) {
            ++reads;
            return GoogleHealth::Summary{date, {{0, {GoogleHealth::Status::Available, 1234}}}};
        });
        QTemporaryFile client; QVERIFY(client.open());
        client.write("{\"installed\":{\"client_id\":\"synthetic.apps.googleusercontent.com\"}}"); client.flush();
        auth.clear(); model.connectGoogle(QUrl::fromLocalFile(client.fileName())); QTRY_VERIFY(auth.isValid()); callback(auth, "code=synthetic");
        if (hardTimeout) {
            QTRY_COMPARE(manager.identityCalls, 1);
            auto timer = manager.identityReply->findChild<QTimer *>("identityRequestDeadline"); QVERIFY(timer);
            QVERIFY(QMetaObject::invokeMethod(timer, "timeout", Qt::DirectConnection));
            manager.identityDelay = 0;
        }
        QTRY_VERIFY(model.sessionStatus().contains("Retrying verification once"));
        QCOMPARE(reads.load(), 0);
        QVERIFY(!model.connected() && !model.sessionActive() && model.busy());
        QTRY_VERIFY(model.connected() && !model.busy());
        QCOMPARE(reads.load(), 1); QCOMPARE(manager.calls, 1); QCOMPARE(manager.identityCalls, 2);
        QCOMPARE(model.metric(0).value("value").toString(), QStringLiteral("1234"));
        model.clearSession(); QVERIFY(!model.connected() && !model.sessionActive());
    }

    void temperatureMissingBaselineCaption() {
        GoogleHealth::Summary summary{QDate(2026, 12, 25), {{13,
            {GoogleHealth::Status::Missing, -1, false, GoogleHealth::Issue::BaselineUnavailable}}}};
        HealthModel::seedSession(summary);
        HealthModel missing;
        QCOMPARE(missing.metric(13).value("value").toString(), QString::fromUtf8("—"));
        QVERIFY(missing.metric(13).value("detail").toString().contains("baseline not provided"));
        summary.metrics[13] = {GoogleHealth::Status::Held, -1, false, GoogleHealth::Issue::TemperatureFields};
        HealthModel::seedSession(summary);
        HealthModel invalid;
        QVERIFY(invalid.metric(13).value("detail").toString().contains("fields failed validation"));
        summary.metrics[13] = {GoogleHealth::Status::Available, 10000};
        HealthModel::seedSession(summary);
        HealthModel zero;
        QCOMPARE(zero.metric(13).value("value").toString(), QString::fromUtf8("0.00 °F"));
    }

    void temperatureDateFilteringIsVisibleAndSessionBound() {
        using namespace GoogleHealth;
        Metric metric{Status::Missing, -1, false, Issue::NoMatchingRecordDate};
        metric.temperatureDateFiltered = true;
        Summary summary{QDate(2026, 12, 25), {{13, metric}}};
        summary.sourceState = SourceState::Complete;
        summary.sourceCategories = summary.sourceExpected = 8;
        summary.sourceTemperatureDateFiltered = true;
        HealthModel::seedSession(summary);
        HealthModel model;
        QCOMPARE(model.metric(13).value("value").toString(), QString::fromUtf8("—"));
        QVERIFY(model.metric(13).value("detail").toString().contains("No matching temperature record"));
        QVERIFY(model.syncCoverage().contains("1 of 1 checked"));
        QVERIFY(model.syncCoverage().contains("8 of 8 checked"));
        QCOMPARE(model.syncIssues().count("Records outside selected date excluded"), 2);
        QVERIFY(!model.syncIssues().contains("2026"));
        model.clearSession();
        QVERIFY(model.syncIssues().isEmpty());
        metric = {Status::Available, 9950};
        metric.temperatureDateFiltered = true;
        summary.metrics[13] = metric;
        HealthModel::seedSession(summary);
        HealthModel matching;
        QCOMPARE(matching.metric(13).value("value").toString(), QString::fromUtf8("-0.90 °F"));
        QVERIFY(matching.metric(13).value("detail").toString().contains("Other dates excluded"));
    }

    void multipleTemperaturePresentationIsBoundedAndExplicit() {
        GoogleHealth::Metric metric{GoogleHealth::Status::Multiple};
        metric.readings = {9950, 10025}; metric.recordCount = 3; metric.missingBaselines = 1;
        GoogleHealth::Summary summary{QDate(2026, 12, 25), {{13, metric}}};
        HealthModel::seedSession(summary);
        HealthModel model;
        const auto view = model.metric(13);
        QCOMPARE(view.value("value").toString(), QString::fromUtf8("-0.90 °F · 0.45 °F"));
        QVERIFY(view.value("multiple").toBool());
        QVERIFY(view.value("detail").toString().contains("3 daily records"));
        QVERIFY(view.value("detail").toString().contains("1 without baseline"));
        QVERIFY(view.value("detail").toString().contains("sources not identified"));
        metric.readings = {9900, 9920, 9940, 9960, 9980, 10000}; metric.recordCount = 8; metric.missingBaselines = 2;
        summary.metrics[13] = metric; HealthModel::seedSession(summary);
        HealthModel many;
        QVERIFY(many.metric(13).value("value").toString().contains("+2 more variations"));
        QVERIFY(!many.metric(13).value("value").toString().contains("0.00"));
        metric.readings.clear(); summary.metrics[13] = metric; HealthModel::seedSession(summary);
        HealthModel empty;
        QCOMPARE(empty.metric(13).value("value").toString(), QString::fromUtf8("—"));
    }

    void asynchronousRefreshAndDisconnect() {
        Manager manager;
        QUrl auth;
        TestAccount account(&manager, [&](const QUrl &url) { auth = url; return true; });
        const QDate day = QDate::currentDate();
        GoogleHealth::Summary summary{day, {{0, {GoogleHealth::Status::Available, 7420}}}};
        summary.history.insert(0, {1, 2, 3, 4, 5, 6, 7});
        summary.descriptions.insert(3, "LIGHT 282m");
        summary.fetchedAt = QDateTime::currentDateTimeUtc();
        std::atomic_int reads{0};
        std::atomic_bool denied{false};
        std::atomic_bool block{false};
        QSemaphore gate;
        HealthModel model(&account, [&](QDate date, const QByteArray &, const std::shared_ptr<std::atomic_bool> &) {
            reads.fetch_add(1);
            if (block.load())
                gate.tryAcquire(1, 5000);
            auto result = summary;
            result.date = date;
            if (denied.load())
                result.metrics[0] = {GoogleHealth::Status::Denied, -1};
            return result;
        });
        QTemporaryFile client;
        QVERIFY(client.open());
        client.write("{\"installed\":{\"client_id\":\"synthetic.apps.googleusercontent.com\"}}");
        client.flush();
        const auto connectAccount = [&] {
            auth.clear(); model.connectGoogle(QUrl::fromLocalFile(client.fileName())); QTRY_VERIFY(auth.isValid());
            QVERIFY(model.busy());
            callback(auth, "code=synthetic");
        };
        connectAccount();
        QTRY_VERIFY(model.connected() && !model.busy() && model.sessionActive());
        QVERIFY(model.metaObject()->indexOfProperty("demo") < 0);
        QCOMPARE(model.metric(0).value("value").toString(), QStringLiteral("7420"));
        QCOMPARE(model.history(0).size(), 7);
        QVERIFY(model.metric(3).value("value").toString().contains("LIGHT"));
        QVERIFY(model.metric(19).value("detail").toString().contains("Fetched"));
        QVERIFY(model.metric(17).value("detail").toString().contains("Not available"));
        model.refresh();
        QTRY_VERIFY(!model.busy());
        QVERIFY(reads.load() >= 2);
        denied.store(true);
        model.refresh();
        QTRY_VERIFY(!model.connected() && !model.busy());
        QVERIFY(!model.sessionActive());
        QVERIFY(model.sessionStatus().contains("Access changed"));
        denied.store(false);
        block.store(true);
        connectAccount();
        QTRY_VERIFY(model.connected() && reads.load() >= 4);
        model.refresh(); // Overlapping refresh is ignored.
        model.clearSession();
        connectAccount(); // Reconnect while the cancelled reader is still finishing.
        QTRY_VERIFY(model.connected());
        block.store(false);
        gate.release();
        QTRY_VERIFY(!model.busy() && model.sessionActive());
        QVERIFY(reads.load() >= 5);
        QSignalSpy changed(&model, &HealthModel::sessionChanged);
        QSignalSpy recordsChanged(&model, &HealthModel::dataChanged);
        model.clearSession();
        QVERIFY(!model.connected() && !model.sessionActive());
        QCOMPARE(changed.count(), 1);
        QCOMPARE(recordsChanged.count(), 1);
        // A second immediate Disconnect must not repeat the local transition.
        // The later keyring-cleanup result can still publish status separately.
        model.clearSession();
        QCOMPARE(changed.count(), 1);
        QCOMPARE(recordsChanged.count(), 1);
    }

    void sharedDateSnapshotsAndProgressDoNotInvalidateData() {
        Manager manager; QUrl auth;
        TestAccount account(&manager, [&](const QUrl &url) { auth = url; return true; });
        std::atomic_int reads{0};
        std::atomic_bool slow{false};
        HealthModel model(&account, [&](QDate date, const QByteArray &, const std::shared_ptr<std::atomic_bool> &) {
            const int count = ++reads;
            if (slow.load()) QThread::msleep(2200);
            else QThread::msleep(60);
            const int value = date == QDate::currentDate() ? 1000 + count : 2000 + count;
            GoogleHealth::Summary snapshot{date, {{0, {GoogleHealth::Status::Available, value}}}};
            snapshot.history[0] = {value, 2, 3, 4, 5, 6, 7};
            return snapshot;
        });
        QTemporaryFile client; QVERIFY(client.open());
        client.write(R"({"installed":{"client_id":"synthetic.apps.googleusercontent.com"}})"); client.flush();
        model.connectGoogle(QUrl::fromLocalFile(client.fileName()));
        QTRY_VERIFY(auth.isValid()); callback(auth, "code=synthetic");
        QTRY_VERIFY(model.connected() && !model.busy() && model.sessionActive());
        QCOMPARE(reads.load(), 1);
        const auto today = model.metricRows().first().toMap().value("value").toString();
        const auto todayHistory = model.stepsHistory();
        model.setRecordDayOffset(1);
        QTRY_VERIFY(!model.busy() && model.sessionActive());
        QCOMPARE(reads.load(), 2);
        const auto yesterday = model.metricRows().first().toMap().value("value").toString();
        QVERIFY(yesterday != today);
        model.setRecordDayOffset(0);
        QVERIFY(model.sessionActive() && !model.busy());
        QCOMPARE(model.metricRows().first().toMap().value("value").toString(), today);
        QCOMPARE(model.stepsHistory(), todayHistory);
        QCOMPARE(reads.load(), 2);
        model.setRecordDayOffset(1);
        QCOMPARE(model.metricRows().first().toMap().value("value").toString(), yesterday);
        QCOMPARE(reads.load(), 2);

        slow.store(true);
        QSignalSpy changes(&model, &HealthModel::dataChanged);
        QSignalSpy status(&model, &HealthModel::statusChanged);
        model.refresh();
        QTRY_VERIFY(model.busy() && reads.load() == 3);
        QTRY_VERIFY(status.count() >= 2); // start and progress tick
        QCOMPARE(changes.count(), 0);
        QCOMPARE(model.metricRows().first().toMap().value("value").toString(), yesterday);
        QTRY_VERIFY(!model.busy());
        QCOMPARE(changes.count(), 1);
        QVERIFY(model.metricRows().first().toMap().value("value").toString() != yesterday);

        model.refresh();
        QTRY_COMPARE(reads.load(), 4);
        model.setRecordDayOffset(0); // cancel and show already-loaded day immediately
        QCOMPARE(model.metricRows().first().toMap().value("value").toString(), today);
        QTRY_VERIFY(!model.busy());
        QCOMPARE(reads.load(), 4); // no redundant read of the cached day
        QCOMPARE(model.metricRows().first().toMap().value("value").toString(), today);
        model.clearSession();
        QVERIFY(!model.sessionActive() && model.stepsHistory().isEmpty());
        model.setRecordDayOffset(1);
        QVERIFY(!model.sessionActive());
    }

    void todayAndYesterday() {
        HealthModel model;
        QCOMPARE(model.recordDayOffset(), 0);
        QCOMPARE(model.recordDate(), QDate::currentDate().toString(Qt::ISODate));
        QSignalSpy changed(&model, &HealthModel::recordDayChanged);
        model.setRecordDayOffset(-1);
        model.setRecordDayOffset(366);
        QCOMPARE(changed.count(), 0);
        model.setRecordDayOffset(1);
        QCOMPARE(model.recordDate(), QDate::currentDate().addDays(-1).toString(Qt::ISODate));
        QCOMPARE(changed.count(), 1);
        model.setRecordDayOffset(1);
        QCOMPARE(changed.count(), 1);
        model.setRecordDayOffset(0);
        QCOMPARE(model.recordDate(), QDate::currentDate().toString(Qt::ISODate));
        QVERIFY(!model.busy());
    }

    void partialRefreshKeepsOnlyExplicitlyStaleSameDayValues() {
        Manager manager;
        QUrl auth;
        TestAccount account(&manager, [&](const QUrl &url) { auth = url; return true; });
        std::atomic_int mode{0};
        HealthModel model(&account, [&](QDate date, const QByteArray &, const std::shared_ptr<std::atomic_bool> &) {
            GoogleHealth::Summary result{date, {}};
            result.elapsedMs = 250;
            result.range.query = {0, 7, true}; result.range.end = date;
            if (mode.load() == 0) {
                result.metrics[0] = {GoogleHealth::Status::Available, 1234};
                result.metrics[2] = {GoogleHealth::Status::Available, 462};
                result.metrics[2].origin = "Fitbit";
                result.sourceState = GoogleHealth::SourceState::Complete;
                result.origins = {{"Fitbit", {2}, 1}};
                result.sleepRecords = {{"Fitbit", "23:10 – 07:30", 462, true}};
                result.metrics[13] = {GoogleHealth::Status::Multiple};
                result.metrics[13].readings = {9950, 10025};
                result.metrics[13].recordCount = 2;
                result.metrics[13].temperatureDateFiltered = true;
                result.fetchedAt = QDateTime::currentDateTimeUtc();
                result.metrics[0].fetchedAt = result.fetchedAt;
                result.metrics[2].fetchedAt = result.fetchedAt;
                result.metrics[13].fetchedAt = result.fetchedAt;
                result.history[0] = {1, 2, 3, 4, 5, 6, 7};
                result.range.points = {{date, {GoogleHealth::Status::Available, 1234}}};
                result.stageTotals = {{"LIGHT", 282}};
                result.primaryTimeline = timelineFixture();
                result.descriptions[3] = "LIGHT 282m";
                result.descriptions[10] = "23:10 – 07:30";
            } else if (mode.load() == 1) {
                result.metrics[0] = {GoogleHealth::Status::Held, -1, false, GoogleHealth::Issue::TimeLimit};
                result.metrics[2] = {GoogleHealth::Status::Held, -1, false, GoogleHealth::Issue::Http, 400};
                result.metrics[13] = {GoogleHealth::Status::Held, -1, false, GoogleHealth::Issue::Timeout};
                result.incomplete = true;
                result.range.issue = GoogleHealth::Issue::Timeout;
                result.sourceState = GoogleHealth::SourceState::Partial;
                result.origins = {{"Apple Health", {4}, 1}};
                result.incompleteHistory.insert(0);
            } else {
                result.metrics[0] = {};
                result.metrics[2] = {};
                result.metrics[13] = {GoogleHealth::Status::Missing, -1, false, GoogleHealth::Issue::NoMatchingRecordDate};
                result.metrics[13].temperatureDateFiltered = true;
            }
            return result;
        });
        QTemporaryFile client;
        QVERIFY(client.open());
        client.write("{\"installed\":{\"client_id\":\"synthetic.apps.googleusercontent.com\"}}");
        client.flush();
        auth.clear(); model.connectGoogle(QUrl::fromLocalFile(client.fileName())); QTRY_VERIFY(auth.isValid());
        callback(auth, "code=synthetic");
        QTRY_VERIFY(model.connected() && !model.busy());
        QVERIFY(model.sessionStatus().contains(QDate::currentDate().toString(Qt::ISODate)));
        QCOMPARE(model.metric(0).value("value").toString(), QStringLiteral("1234"));
        model.openHistory(); QTRY_VERIFY(!model.busy());
        QVERIFY(!model.rangeRows().isEmpty());
        const auto temperatures = model.metric(13).value("value").toString();
        QVERIFY(temperatures.contains("0.45"));
        QCOMPARE(model.sourceOrigins().first().toMap().value("label").toString(), QStringLiteral("Fitbit"));
        QCOMPARE(model.sourceSleepRecords().size(), 1);
        mode.store(1);
        model.refresh();
        QTRY_VERIFY(!model.busy());
        QVERIFY(model.sessionStatus().contains("Partial sync"));
        QVERIFY(model.sessionStatus().contains("Origins partial"));
        QCOMPARE(model.sourceOrigins().first().toMap().value("label").toString(), QStringLiteral("Apple Health"));
        QVERIFY(model.sourceSleepRecords().isEmpty());
        QVERIFY(model.metric(2).value("detail").toString().contains("Fitbit"));
        QVERIFY(!model.metric(2).value("detail").toString().contains("Apple Health"));
        QCOMPARE(model.metric(0).value("value").toString(), QStringLiteral("1234"));
        QVERIFY(model.metric(0).value("detail").toString().contains("Previous reading"));
        QVERIFY(model.metric(3).value("detail").toString().contains("HTTP 400"));
        QVERIFY(model.metric(10).value("detail").toString().contains("Previous reading"));
        QCOMPARE(model.metric(13).value("value").toString(), temperatures);
        QVERIFY(model.metric(13).value("detail").toString().contains("Previous reading"));
        QVERIFY(model.metric(13).value("detail").toString().contains("2 daily records"));
        QVERIFY(!model.metric(13).value("detail").toString().contains("Other dates excluded"));
        QVERIFY(model.historyStale(0));
        QVERIFY(model.rangeStatus().contains("Previous sync"));
        QVERIFY(!model.rangeRows().isEmpty());
        QVERIFY(!model.sleepSegments().isEmpty());
        QVERIFY(model.sleepTimeline().value("stale").toBool());
        QCOMPARE(model.history(0).size(), 7);
        mode.store(2);
        model.refresh();
        QTRY_VERIFY(!model.busy());
        QCOMPARE(model.metric(0).value("value").toString(), QString::fromUtf8("—"));
        QCOMPARE(model.metric(13).value("value").toString(), QString::fromUtf8("—"));
        QVERIFY(model.metric(13).value("detail").toString().contains("No matching temperature record"));
        QVERIFY(!model.metric(13).value("detail").toString().contains("Previous reading"));
        QVERIFY(model.sessionStatus().contains("date-filtered"));
        QVERIFY(model.history(0).isEmpty());
        QVERIFY(model.sleepTimeline().isEmpty());
        mode.store(0);
        model.refresh();
        QTRY_VERIFY(!model.busy());
        mode.store(1);
        model.setRecordDayOffset(1);
        QTRY_VERIFY(!model.busy());
        QVERIFY(model.sessionStatus().contains(QDate::currentDate().addDays(-1).toString(Qt::ISODate)));
        QCOMPARE(model.metric(0).value("value").toString(), QString::fromUtf8("—"));
        QVERIFY(!model.historyStale(0));
        QCOMPARE(model.metric(13).value("value").toString(), QString::fromUtf8("—"));
        model.clearSession();
        QVERIFY(!model.sessionActive());
    }

    void syncDiagnosticsAreFixedAndClearWithSession() {
        using namespace GoogleHealth;
        Summary summary{QDate(2026, 12, 25), {{9, {Status::Held, -1, false, Issue::InvalidResponse}}}};
        summary.metrics[9].check = Check::SessionTime;
        summary.metrics[9].origin = "never-print-private-device";
        summary.descriptions[9] = "never-print-private-description";
        summary.sourceFailures.insert(9, {Issue::InvalidResponse, 0, Check::SessionTime});
        summary.sourceState = SourceState::Partial;
        HealthModel::seedSession(summary);
        HealthModel model;
        const auto details = model.syncIssues();
        QVERIFY(details.contains("Daily"));
        QVERIFY(details.contains("Origins"));
        QCOMPARE(details.count("session-time"), 2);
        QVERIFY(!details.contains("never-print"));
        model.clearSession();
        QVERIFY(model.syncIssues().isEmpty());
    }

    void originPresentationClearsAndNeverInventsDeviceModels() {
        HealthModel blank;
        QVERIFY(blank.sourceOrigins().isEmpty() && blank.sourceSleepRecords().isEmpty());
        QVERIFY(blank.sourceNote().contains("after Google sync"));
        QVERIFY(blank.sourceSleepNote().isEmpty());
        GoogleHealth::Summary summary{QDate::currentDate(), {{2, {GoogleHealth::Status::Available, 420}}}};
        summary.sourceState = GoogleHealth::SourceState::Complete;
        summary.origins = {{"Apple Health", {2, 4}, 2}, {"Fitbit", {2}, 1}};
        summary.sleepRecords = {{"Apple Health", "23:00 – 07:00", 420, true}, {"Fitbit", "23:20 – 07:20", -1, false}};
        summary.sourceCategories = 8; summary.sourceRecordCount = 3; summary.unknownOrigins = 1;
        summary.omittedOrigins = 2; summary.omittedSleepRecords = 4;
        summary.metrics[2].origin = "Apple Health";
        summary.descriptions[3] = "Light 4h";
        HealthModel::seedSession(summary);
        HealthModel model;
        QVERIFY(model.sourceNote().contains("8 datasets checked"));
        QVERIFY(model.sourceNote().contains("3 records"));
        QVERIFY(model.sourceNote().contains("1 origins not reported"));
        QVERIFY(model.sourceNote().contains("2 more origin groups"));
        QCOMPARE(model.sourceOrigins().size(), 2);
        QVERIFY(model.sourceOrigins().first().toMap().value("detail").toString().contains("Resting heart rate"));
        QCOMPARE(model.sourceSleepRecords().last().toMap().value("duration").toString(), QString::fromUtf8("—"));
        QVERIFY(model.sourceSleepRecords().first().toMap().value("selected").toBool());
        QVERIFY(model.sourceSleepNote().contains("not added together"));
        QVERIFY(model.sourceSleepNote().contains("4 more"));
        QVERIFY(model.metric(2).value("detail").toString().contains("Apple Health"));
        QVERIFY(!model.metric(2).value("detail").toString().contains("all sources"));
        QVERIFY(model.metric(3).value("detail").toString().contains("Apple Health"));
        QSignalSpy changed(&model, &HealthModel::sessionChanged);
        QVERIFY(model.metaObject()->indexOfProperty("demo") < 0);
        QVERIFY(!model.sourceOrigins().isEmpty() && !model.sourceSleepRecords().isEmpty());
        QVERIFY(!model.sourceSleepNote().isEmpty());
        QCOMPARE(changed.count(), 0);
        QCOMPARE(model.sourceOrigins().size(), 2);
        model.setRecordDayOffset(1);
        QVERIFY(model.sourceOrigins().isEmpty() && model.sourceSleepRecords().isEmpty());
        QVERIFY(!model.sessionActive());
        model.clearSession();
        QVERIFY(model.sourceOrigins().isEmpty());
        for (const auto state : {GoogleHealth::SourceState::NotRead, GoogleHealth::SourceState::Denied, GoogleHealth::SourceState::Partial}) {
            summary.sourceState = state; summary.origins.clear(); summary.sleepRecords.clear();
            HealthModel::seedSession(summary); HealthModel status;
            QVERIFY(!status.sourceNote().isEmpty());
            if (state == GoogleHealth::SourceState::Partial) {
                QVERIFY(status.sourceSleepNote().contains("incomplete"));
                QVERIFY(status.sourceSleepNote().contains("No individual"));
            }
        }
        summary.metrics[2].origin.clear();
        HealthModel::seedSession(summary); HealthModel unknown;
        QVERIFY(unknown.metric(3).value("detail").toString().contains("origin not reported"));
    }

    void expiredAccessRenewsOnceWithoutBrowser() {
        Manager manager; QUrl auth; int browsers = 0; std::atomic_int reads{0};
        TestAccount account(&manager, [&](const QUrl &url) { auth = url; ++browsers; return true; });
        HealthModel model(&account, [&](QDate date, const QByteArray &, const std::shared_ptr<std::atomic_bool> &) {
            const auto attempt = ++reads;
            GoogleHealth::Summary summary{date, {}};
            if (attempt == 1) summary.metrics[0] = {GoogleHealth::Status::Denied, -1, false, GoogleHealth::Issue::Http, 401};
            else summary.metrics[0] = {GoogleHealth::Status::Available, 10};
            return summary;
        });
        QTemporaryFile client; QVERIFY(client.open());
        client.write("{\"installed\":{\"client_id\":\"synthetic.apps.googleusercontent.com\"}}"); client.flush();
        model.connectGoogle(QUrl::fromLocalFile(client.fileName())); QTRY_VERIFY(auth.isValid());
        callback(auth, "code=synthetic"); QTRY_VERIFY(model.sessionActive() && !model.busy());
        QCOMPARE(reads.load(), 2); QCOMPARE(browsers, 1); QCOMPARE(manager.calls, 2);
        QCOMPARE(model.metric(0).value("value").toString(), QStringLiteral("10"));
        QVERIFY(account.remembered());
    }

    void selectedWidgetsAndLiveOnlyData() {
        HealthModel model;
        QVERIFY(model.saveWidgets({19, 3, 4, 0}));
        QVERIFY(!model.saveWidgets({0, 0, 1, 2}));
        QVERIFY(!model.saveWidgets({0, 1, 2, 20}));
        QVERIFY(!model.saveWidgets({0, 1, 2}));
        QVERIFY(!model.saveWidgets({0, 1, 2, 3.5}));
        QCOMPARE(model.dashboardSlots(), QVariantList({19, 3, 4, 0}));
        model.resetWidgets();
        QCOMPARE(model.dashboardSlots(), QVariantList({0, 1, 3, 5}));
        QVERIFY(model.metaObject()->indexOfProperty("demo") < 0);
        QCOMPARE(model.metric(0).value("value").toString(), QString::fromUtf8("—"));
        QVERIFY(model.history(0).isEmpty());
        QVERIFY(model.sleepSegments().isEmpty());
        QVERIFY(model.history(0).isEmpty());
    }
};

int main(int argc, char **argv) {
    QTemporaryDir config;
    if (!config.isValid()) return 2;
    qputenv("XDG_CONFIG_HOME", config.path().toUtf8());
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication app(argc, argv);
    ModelTest test;
    return QTest::qExec(&test, argc, argv);
}
#include "model_test.moc"
