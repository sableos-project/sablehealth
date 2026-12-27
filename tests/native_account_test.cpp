// SPDX-License-Identifier: Apache-2.0
#include "NativeAccount.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QTcpSocket>
#include <QTemporaryFile>
#include <QUrlQuery>
#include <QtTest>

namespace {
QByteArray tokenBody() {
    return QJsonDocument(QJsonObject{{"scope", NativeAccount::scopes().join(' ')},
                                    {"token_type", "Bearer"}, {"access_token", "synthetic.token"},
                                    {"expires_in", 3600}}).toJson();
}
class Reply final : public QNetworkReply {
public:
    QByteArray data;
    explicit Reply(QByteArray body, QObject *parent) : QNetworkReply(parent), data(std::move(body)) {
        open(QIODevice::ReadOnly | QIODevice::Unbuffered);
        QTimer::singleShot(0, this, [this] { emit readyRead(); setFinished(true); emit finished(); });
    }
    void abort() override { setError(OperationCanceledError, "synthetic"); setFinished(true); emit finished(); }
    qint64 bytesAvailable() const override { return data.size() + QNetworkReply::bytesAvailable(); }
    qint64 readData(char *out, qint64 count) override {
        const auto size = qMin(count, qint64(data.size()));
        if (!size) return -1;
        memcpy(out, data.constData(), size_t(size)); data.remove(0, size); return size;
    }
};
class Manager final : public QNetworkAccessManager {
public:
    QByteArray body = tokenBody();
    int calls = 0;
    QNetworkReply *createRequest(Operation operation, const QNetworkRequest &request, QIODevice *data) override {
        ++calls;
        Q_ASSERT(operation == PostOperation);
        Q_ASSERT(request.url().toString() == "https://oauth2.googleapis.com/token");
        Q_ASSERT(data);
        Q_ASSERT(data->readAll().contains("code_verifier="));
        return new Reply(body, this);
    }
};
void callback(const QUrl &url, const QByteArray &code, bool validState = true) {
    const QUrlQuery auth(url);
    const auto redirect = QUrl(auth.queryItemValue("redirect_uri"));
    auto *socket = new QTcpSocket;
    QObject::connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
    QObject::connect(socket, &QTcpSocket::connected, socket, [=] {
        socket->write("GET /?state=" + (validState ? auth.queryItemValue("state").toLatin1() : "wrong")
                      + "&" + code + " HTTP/1.1\r\nHost: 127.0.0.1:" + QByteArray::number(redirect.port()) + "\r\n\r\n");
    });
    socket->connectToHost("127.0.0.1", quint16(redirect.port()));
}
}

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
        callback(url, "code=synthetic");
        QTRY_COMPARE(authorized.count(), 1);
        QVERIFY(account.connected());
        QCOMPARE(account.token(), QByteArray("synthetic.token"));
        account.disconnectAccount();
        QVERIFY(!account.connected());
        account.authorize(QUrl::fromLocalFile(client.fileName()));
        callback(url, "error=access_denied");
        QTest::qWait(30);
        QVERIFY(!account.connected());
        manager.body = "{}";
        account.authorize(QUrl::fromLocalFile(client.fileName()));
        callback(url, "code=synthetic");
        QTRY_COMPARE(manager.calls, 2);
        QTest::qWait(30);
        QVERIFY(!account.connected());
    }
};
QTEST_GUILESS_MAIN(NativeAccountTest)
#include "native_account_test.moc"
