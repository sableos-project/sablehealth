// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QPointer>
#include <QTcpServer>
#include <QTimer>
#include <QUrl>
#include <functional>

class QNetworkReply;

// Qt platform adapter. Credentials never enter QML properties, logs or storage.
class NativeAccount final : public QObject {
    Q_OBJECT
public:
    using Browser = std::function<bool(const QUrl &)>;
    explicit NativeAccount(QObject *parent = nullptr);
    NativeAccount(QNetworkAccessManager *network, Browser browser, QObject *parent = nullptr);
    void authorize(const QUrl &clientFile);
    void disconnectAccount();
    QByteArray token() const;
    bool connected() const;
    bool pending() const;
    static QStringList scopes();
    static QByteArray challenge(const QByteArray &verifier);
    static QByteArray acceptedToken(const QByteArray &body);
signals:
    void authorized();
    void stateChanged(const QString &message);
private:
    QNetworkAccessManager *m_network;
    Browser m_browser;
    QTcpServer m_server;
    QTimer m_deadline;
    QTimer m_expiry;
    QByteArray m_client, m_secret, m_state, m_verifier, m_token, m_candidate;
    QString m_redirect;
    quint64 m_generation = 0;
    int m_identityAttempts = 0;
    QPointer<QNetworkReply> m_identityReply;
    void receiveCallback();
    void exchange(const QByteArray &code);
    void checkIdentity();
    bool retryIdentity(QNetworkReply *response, bool timedOut);
    void readReply(QNetworkReply *reply, std::function<void(QNetworkReply *, const QByteArray &)> complete);
    void fail(const QString &message);
};
