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
};
QTEST_GUILESS_MAIN(NativeAccountTest)
#include "native_account_test.moc"
