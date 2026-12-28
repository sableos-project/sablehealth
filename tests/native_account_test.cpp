// SPDX-License-Identifier: Apache-2.0
#include "AccountHarness.h"
using namespace NativeTest;

class NativeAccountTest : public QObject {
    Q_OBJECT
private slots:
    void policyAndFailures() {
        QCOMPARE(NativeAccount::challenge("dBjftJeZ4CVP-mB92K27uhbUJU1p1r_wW1gFWFOEjXk"),
                 QByteArray("E9Melhoa2OwvFrEMTJguCHaoeK1t8URWbuGJSstw-cM"));
        QCOMPARE(NativeAccount::acceptedToken(tokenBody()), QByteArray("synthetic.token"));
        for (const QByteArray &body : {QByteArray("{}"), QByteArray("not-json"), QByteArray(16385, 'x')})
            QVERIFY(NativeAccount::acceptedToken(body).isEmpty());
        auto wrong = QJsonDocument::fromJson(tokenBody()).object();
        wrong["scope"] = "writeonly";
        QVERIFY(NativeAccount::acceptedToken(QJsonDocument(wrong).toJson()).isEmpty());
        wrong = QJsonDocument::fromJson(tokenBody()).object();
        wrong["token_type"] = "other";
        QVERIFY(NativeAccount::acceptedToken(QJsonDocument(wrong).toJson()).isEmpty());
        wrong["token_type"] = "Bearer"; wrong["access_token"] = "bad\n";
        QVERIFY(NativeAccount::acceptedToken(QJsonDocument(wrong).toJson()).isEmpty());
        Manager manager;
        NativeAccount account(&manager, [](const QUrl &) { return false; });
        QSignalSpy state(&account, &NativeAccount::stateChanged);
        account.authorize(QUrl("https://example.invalid/client"));
        QVERIFY(!account.connected());
        QVERIFY(!state.isEmpty());
        QTemporaryFile client;
        QVERIFY(client.open());
        client.write("{\"installed\":{\"client_id\":\"synthetic.apps.googleusercontent.com\"}}");
        client.flush();
        account.authorize(QUrl::fromLocalFile(client.fileName()));
        QVERIFY(!account.connected());
        account.disconnectAccount();
        account.disconnectAccount();
        client.resize(0); client.seek(0); client.write("{}"); client.flush();
        account.authorize(QUrl::fromLocalFile(client.fileName()));
        QVERIFY(!account.pending());
        QCOMPARE(manager.calls, 0);
    }

    void nativeConsentAndCancellation() {
        Manager manager;
        QTemporaryFile client;
        QVERIFY(client.open());
        client.write("{\"installed\":{\"client_id\":\"synthetic.apps.googleusercontent.com\"}}");
        client.flush();
        QUrl url;
        NativeAccount account(&manager, [&](const QUrl &value) { url = value; return true; });
        QSignalSpy authorized(&account, &NativeAccount::authorized);
        account.authorize(QUrl::fromLocalFile(client.fileName()));
        QCOMPARE(url.scheme(), QStringLiteral("https"));
        callback(url, "code=synthetic", false);
        QTest::qWait(30);
        QCOMPARE(manager.calls, 0);
        callback(url, "code=synthetic%2Bcode");
        QTRY_COMPARE(authorized.count(), 1);
        QVERIFY(manager.lastForm.contains("code=synthetic%2Bcode"));
        QVERIFY(account.connected());
        QCOMPARE(account.token(), QByteArray("synthetic.token"));
        account.disconnectAccount();
        QVERIFY(!account.connected());
        account.authorize(QUrl::fromLocalFile(client.fileName()));
        callback(url, "error=access_denied");
        QTest::qWait(30);
        QVERIFY(!account.connected());
        auto invalidExpiry = QJsonDocument::fromJson(tokenBody()).object();
        invalidExpiry["expires_in"] = 0;
        manager.body = QJsonDocument(invalidExpiry).toJson();
        account.authorize(QUrl::fromLocalFile(client.fileName()));
        callback(url, "code=synthetic");
        QTRY_COMPARE(manager.calls, 2);
        QTest::qWait(30);
        QVERIFY(!account.connected());
        manager.body = "{}";
        account.authorize(QUrl::fromLocalFile(client.fileName()));
        callback(url, "code=synthetic");
        QTRY_COMPARE(manager.calls, 3);
        QTest::qWait(30);
        QVERIFY(!account.connected());
    }

    void linkedProfileIsRequiredBeforeConnected() {
        Manager manager;
        manager.identityDelay = 10000;
        QUrl url;
        NativeAccount account(&manager, [&](const QUrl &value) { url = value; return true; });
        QTemporaryFile client;
        QVERIFY(client.open());
        client.write("{\"installed\":{\"client_id\":\"synthetic.apps.googleusercontent.com\"}}");
        client.flush();
        QSignalSpy authorized(&account, &NativeAccount::authorized);
        account.authorize(QUrl::fromLocalFile(client.fileName()));
        callback(url, "code=synthetic");
        QTRY_COMPARE(manager.identityCalls, 1);
        QVERIFY(account.pending());
        QVERIFY(!account.connected());
        QVERIFY(account.token().isEmpty());
        QCOMPARE(authorized.count(), 0);
        QVERIFY(manager.identityReply);
        manager.identityReply->deliver();
        QTRY_COMPARE(authorized.count(), 1);
        QVERIFY(account.connected());
        QVERIFY(!account.pending());
        QCOMPARE(manager.calls, 1);
    }

    void invalidIdentity_data() {
        QTest::addColumn<int>("status");
        QTest::addColumn<QByteArray>("body");
        QTest::addColumn<QString>("message");
        QTest::newRow("unlinked") << 400 << QByteArray("{\"error\":{\"details\":[{\"reason\":\"ACCOUNT_NOT_LINKED\"}]}}") << QString("Link this personal account");
        for (const int status : {401, 403, 500, 302})
            QTest::newRow(qPrintable(QString::number(status))) << status << QByteArray("{}") << QString("could not be verified");
        for (const auto &body : {QByteArray("{}"), QByteArray("not-json"), QByteArray("{\"healthUserId\":\"bad/id\"}"),
                                 QByteArray("{\"healthUserId\":\"") + QByteArray(64, 'x') + "\"}"})
            QTest::newRow(body.constData()) << 200 << body << QString("could not be verified");
        QTest::newRow("size-limit") << 200 << QByteArray(16385, 'x') << QString("safe limit");
    }

    void invalidIdentity() {
        QFETCH(int, status);
        QFETCH(QByteArray, body);
        QFETCH(QString, message);
        Manager manager;
        manager.identityStatus = status;
        manager.identity = body;
        QUrl url;
        NativeAccount account(&manager, [&](const QUrl &value) { url = value; return true; });
        QTemporaryFile client;
        QVERIFY(client.open());
        client.write("{\"installed\":{\"client_id\":\"synthetic.apps.googleusercontent.com\"}}");
        client.flush();
        QSignalSpy authorized(&account, &NativeAccount::authorized);
        QSignalSpy state(&account, &NativeAccount::stateChanged);
        account.authorize(QUrl::fromLocalFile(client.fileName()));
        callback(url, "code=synthetic");
        QTRY_VERIFY(!account.pending());
        QCOMPARE(manager.identityCalls, status == 500 ? 2 : 1);
        QVERIFY(!account.connected());
        QVERIFY(account.token().isEmpty());
        QCOMPARE(authorized.count(), 0);
        QVERIFY(state.last().first().toString().contains(message));
    }

    void identityDiagnostics_data() {
        QTest::addColumn<int>("status");
        QTest::addColumn<int>("networkError");
        QTest::addColumn<QByteArray>("body");
        QTest::addColumn<QString>("message");
        QTest::newRow("service-disabled") << 403 << 0
            << QByteArray("{\"error\":{\"message\":\"synthetic-private-owner\",\"details\":[{\"reason\":\"SERVICE_DISABLED\",\"metadata\":{\"account\":\"synthetic-private-owner\"}}]}}")
            << QString("HTTP 403 · SERVICE_DISABLED");
        QTest::newRow("unknown-reason-redacted") << 403 << 0
            << QByteArray("{\"error\":{\"message\":\"synthetic-private-owner\",\"details\":[{\"reason\":\"synthetic-private-owner\"}],\"status\":\"PERMISSION_DENIED\"}}")
            << QString("HTTP 403 · PERMISSION_DENIED");
        QTest::newRow("unknown-status-redacted") << 403 << 0
            << QByteArray("{\"error\":{\"status\":\"synthetic-private-owner\"}}") << QString("HTTP 403");
        QTest::newRow("rate-limited") << 429 << 0
            << QByteArray("{\"error\":{\"status\":\"RESOURCE_EXHAUSTED\"}}") << QString("HTTP 429 · RESOURCE_EXHAUSTED");
        QTest::newRow("tls") << 0 << int(QNetworkReply::SslHandshakeFailedError) << QByteArray("{}") << QString("TLS certificate/handshake failed");
        QTest::newRow("dns") << 0 << int(QNetworkReply::HostNotFoundError) << QByteArray("{}") << QString("could not be resolved");
        QTest::newRow("timeout") << 0 << int(QNetworkReply::TimeoutError) << QByteArray("{}") << QString("request timed out");
        QTest::newRow("temporary-network") << 0 << int(QNetworkReply::TemporaryNetworkFailureError) << QByteArray("{}") << QString("Temporary network failure");
        QTest::newRow("refused") << 0 << int(QNetworkReply::ConnectionRefusedError) << QByteArray("{}") << QString("Network error 1");
        QTest::newRow("missing-status") << 0 << 0 << QByteArray("{}") << QString("Missing HTTP status");
        QTest::newRow("invalid-json") << 200 << 0 << QByteArray("not-json") << QString("Invalid JSON response");
        QTest::newRow("invalid-identity") << 200 << 0 << QByteArray("{}") << QString("Invalid identity response");
    }

    void identityDiagnostics() {
        QFETCH(int, status); QFETCH(int, networkError); QFETCH(QByteArray, body); QFETCH(QString, message);
        Manager manager; manager.identityStatus = status; manager.identity = body;
        manager.identityError = QNetworkReply::NetworkError(networkError);
        QUrl url;
        NativeAccount account(&manager, [&](const QUrl &value) { url = value; return true; });
        QTemporaryFile client; QVERIFY(client.open());
        client.write("{\"installed\":{\"client_id\":\"synthetic.apps.googleusercontent.com\"}}"); client.flush();
        QSignalSpy state(&account, &NativeAccount::stateChanged);
        QSignalSpy authorized(&account, &NativeAccount::authorized);
        account.authorize(QUrl::fromLocalFile(client.fileName())); callback(url, "code=synthetic");
        QTRY_VERIFY(!account.pending());
        QVERIFY(state.last().first().toString().contains(message));
        QVERIFY(!state.last().first().toString().contains("synthetic-private"));
        QVERIFY(!account.connected() && account.token().isEmpty());
        QCOMPARE(authorized.count(), 0);
        QCOMPARE(manager.identityCalls, networkError == QNetworkReply::TimeoutError || networkError == QNetworkReply::TemporaryNetworkFailureError ? 2 : 1);
    }

    void transientIdentityRetriesOnceWithoutNewConsent() {
        Manager manager; manager.identityStatuses = {503, 200};
        QUrl url;
        NativeAccount account(&manager, [&](const QUrl &value) { url = value; return true; });
        QTemporaryFile client; QVERIFY(client.open());
        client.write("{\"installed\":{\"client_id\":\"synthetic.apps.googleusercontent.com\"}}"); client.flush();
        QSignalSpy state(&account, &NativeAccount::stateChanged);
        QSignalSpy authorized(&account, &NativeAccount::authorized);
        account.authorize(QUrl::fromLocalFile(client.fileName())); callback(url, "code=synthetic");
        QTRY_COMPARE(manager.identityCalls, 1);
        QVERIFY(!account.connected() && account.token().isEmpty());
        QTRY_VERIFY(state.last().first().toString().contains("Retrying verification once"));
        QVERIFY(account.pending());
        QTRY_VERIFY(account.connected());
        QCOMPARE(manager.identityCalls, 2); QCOMPARE(manager.calls, 1); QCOMPARE(authorized.count(), 1);
        QVERIFY(!account.pending());
    }

    void disconnectCancelsQueuedVerificationRetry() {
        Manager manager; manager.identityStatus = 503;
        QUrl url;
        NativeAccount account(&manager, [&](const QUrl &value) { url = value; return true; });
        QTemporaryFile client; QVERIFY(client.open());
        client.write("{\"installed\":{\"client_id\":\"synthetic.apps.googleusercontent.com\"}}"); client.flush();
        QSignalSpy state(&account, &NativeAccount::stateChanged);
        account.authorize(QUrl::fromLocalFile(client.fileName())); callback(url, "code=synthetic");
        QTRY_VERIFY(state.last().first().toString().contains("Retrying verification once"));
        account.disconnectAccount(); QTest::qWait(550);
        QCOMPARE(manager.identityCalls, 1);
        QVERIFY(!account.pending() && !account.connected() && account.token().isEmpty());
    }

    void retryAfterPreventsImmediateRetry() {
        Manager manager; manager.identityStatus = 503; manager.identityRetryAfter = "30";
        QUrl url;
        NativeAccount account(&manager, [&](const QUrl &value) { url = value; return true; });
        QTemporaryFile client; QVERIFY(client.open());
        client.write("{\"installed\":{\"client_id\":\"synthetic.apps.googleusercontent.com\"}}"); client.flush();
        account.authorize(QUrl::fromLocalFile(client.fileName())); callback(url, "code=synthetic");
        QTRY_VERIFY(!account.pending());
        QCOMPARE(manager.identityCalls, 1);
        QVERIFY(!account.connected() && account.token().isEmpty());
    }

    void tokenEndpointFailureIsSeparateAndNeverRetried() {
        Manager manager; manager.tokenStatus = 400; manager.body = "{\"error\":\"invalid_grant\",\"error_description\":\"synthetic-private-owner\"}";
        QUrl url;
        NativeAccount account(&manager, [&](const QUrl &value) { url = value; return true; });
        QTemporaryFile client; QVERIFY(client.open());
        client.write("{\"installed\":{\"client_id\":\"synthetic.apps.googleusercontent.com\"}}"); client.flush();
        QSignalSpy state(&account, &NativeAccount::stateChanged);
        account.authorize(QUrl::fromLocalFile(client.fileName())); callback(url, "code=synthetic");
        QTRY_VERIFY(!account.pending());
        QVERIFY(state.last().first().toString().contains("Authorization failed · HTTP 400 · invalid_grant"));
        QVERIFY(!state.last().first().toString().contains("synthetic-private"));
        QCOMPARE(manager.calls, 1); QCOMPARE(manager.identityCalls, 0);
        QVERIFY(!account.connected() && account.token().isEmpty());
        manager.tokenStatus = 0; manager.body = tokenBody();
        account.authorize(QUrl::fromLocalFile(client.fileName())); callback(url, "code=synthetic");
        QTRY_VERIFY(!account.pending());
        QVERIFY(state.last().first().toString().contains("Missing HTTP status"));
        QCOMPARE(manager.calls, 2); QCOMPARE(manager.identityCalls, 0);
        QVERIFY(!account.connected() && account.token().isEmpty());
    }

    void disconnectOrExpiryDiscardsPendingIdentity_data() {
        QTest::addColumn<bool>("expire");
        QTest::newRow("disconnect") << false;
        QTest::newRow("expiry") << true;
    }

    void disconnectOrExpiryDiscardsPendingIdentity() {
        QFETCH(bool, expire);
        Manager manager;
        manager.identityDelay = 10000;
        if (expire) {
            auto token = QJsonDocument::fromJson(tokenBody()).object();
            token["expires_in"] = 1;
            manager.body = QJsonDocument(token).toJson();
        }
        QUrl url;
        NativeAccount account(&manager, [&](const QUrl &value) { url = value; return true; });
        QTemporaryFile client;
        QVERIFY(client.open());
        client.write("{\"installed\":{\"client_id\":\"synthetic.apps.googleusercontent.com\"}}");
        client.flush();
        QSignalSpy authorized(&account, &NativeAccount::authorized);
        account.authorize(QUrl::fromLocalFile(client.fileName()));
        callback(url, "code=synthetic");
        QTRY_COMPARE(manager.identityCalls, 1);
        if (!expire)
            account.disconnectAccount();
        QTRY_VERIFY(!account.pending());
        QVERIFY(manager.identityReply);
        manager.identityReply->deliver();
        QVERIFY(!account.connected());
        QVERIFY(account.token().isEmpty());
        QCOMPARE(authorized.count(), 0);
    }
};
QTEST_GUILESS_MAIN(NativeAccountTest)
#include "native_account_test.moc"
