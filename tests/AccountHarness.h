// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "NativeAccount.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QPointer>
#include <QTcpSocket>
#include <QTemporaryFile>
#include <QUrlQuery>
#include <QtTest>

namespace NativeTest {
QByteArray tokenBody() {
    return QJsonDocument(QJsonObject{{"scope", NativeAccount::scopes().join(' ')},
                                    {"token_type", "Bearer"}, {"access_token", "synthetic.token"},
                                    {"expires_in", 3600}}).toJson();
}
class Reply final : public QNetworkReply {
public:
    QByteArray data;
    explicit Reply(QByteArray body, QObject *parent, int status = 200, int delay = 0)
        : QNetworkReply(parent), data(std::move(body)) {
        setAttribute(QNetworkRequest::HttpStatusCodeAttribute, status);
        if (status >= 400)
            setError(ContentAccessDenied, "synthetic");
        open(QIODevice::ReadOnly | QIODevice::Unbuffered);
        QTimer::singleShot(delay, this, [this] { deliver(); });
    }
    void deliver() {
        if (isFinished()) return;
        emit readyRead();
        if (!isFinished()) { setFinished(true); emit finished(); }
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
    QByteArray lastForm;
    int calls = 0;
    QByteArray identity = "{\"name\":\"users/me/identity\",\"healthUserId\":\"synthetic-health-id\"}";
    int identityStatus = 200;
    int identityDelay = 0;
    int identityCalls = 0;
    QPointer<Reply> identityReply;
    QNetworkReply *createRequest(Operation operation, const QNetworkRequest &request, QIODevice *data) override {
        if (operation == GetOperation) {
            ++identityCalls;
            Q_ASSERT(request.url().toString() == "https://health.googleapis.com/v4/users/me/identity");
            Q_ASSERT(request.rawHeader("Authorization") == "Bearer synthetic.token");
            Q_ASSERT(!data);
            Q_ASSERT(request.attribute(QNetworkRequest::RedirectPolicyAttribute).toInt() == QNetworkRequest::ManualRedirectPolicy);
            identityReply = new Reply(identity, this, identityStatus, identityDelay);
            return identityReply;
        }
        ++calls;
        Q_ASSERT(operation == PostOperation);
        Q_ASSERT(request.url().toString() == "https://oauth2.googleapis.com/token");
        Q_ASSERT(data);
        lastForm = data->readAll();
        Q_ASSERT(lastForm.contains("code_verifier="));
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

