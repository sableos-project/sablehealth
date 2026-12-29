// SPDX-License-Identifier: Apache-2.0
#include "CredentialStore.h"
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusVariant>
#include <QDBusVirtualObject>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

class FakeSecrets final : public QDBusVirtualObject {
public:
    QString fault;
    QByteArray value;
    QString introspect(const QString &) const override { return {}; }
    bool handleMessage(const QDBusMessage &message, const QDBusConnection &bus) override {
        const auto method = message.member();
        const auto args = message.arguments();
        const auto path = [](const char *text) { return QVariant::fromValue(QDBusObjectPath(QString::fromLatin1(text))); };
        QVariantList output;
        if (method == "Fault") { fault = args[0].toString(); }
        else if ((fault == "service" && method != "Close") || (fault == "session" && method == "OpenSession")
                 || (fault == "read" && method == "GetSecret") || (fault == "write" && method == "CreateItem")
                 || (fault == "delete" && method == "Delete")) {
            bus.send(message.createErrorReply("org.freedesktop.Secret.Error.IsLocked", "synthetic error")); return true;
        } else if (method == "ReadAlias") output = {path(fault == "no-collection" ? "/" : "/org/freedesktop/secrets/collection/test")};
        else if (method == "Get") output = {QVariant::fromValue(QDBusVariant(fault == "invalid-lock" ? QVariant(2) : QVariant(fault == "locked")))};
        else if (method == "OpenSession") output = {QVariant::fromValue(QDBusVariant(QString{})), path("/org/freedesktop/secrets/session/test")};
        else if (method == "SearchItems") {
            QList<QDBusObjectPath> unlocked, locked;
            if (!value.isEmpty()) (fault == "locked" ? locked : unlocked).append(QDBusObjectPath("/org/freedesktop/secrets/item/test"));
            if (fault == "duplicate") unlocked.append(QDBusObjectPath("/org/freedesktop/secrets/item/second"));
            output = {QVariant::fromValue(unlocked), QVariant::fromValue(locked)};
        } else if (method == "CreateItem") {
            const auto properties = qdbus_cast<QVariantMap>(args[0]);
            const auto attributes = qdbus_cast<QMap<QString, QString>>(properties.value("org.freedesktop.Secret.Item.Attributes"));
            if (attributes.value("application") != "org.sableos.SableHealth" || attributes.value("purpose") != "google-health-readonly-v1") return false;
            value = qdbus_cast<KeyringSecret>(args[1]).value;
            output = {path("/org/freedesktop/secrets/item/test"), path(fault == "prompt" ? "/org/freedesktop/secrets/prompt/test" : "/")};
        } else if (method == "GetSecret") {
            KeyringSecret secret{QDBusObjectPath("/org/freedesktop/secrets/session/test"), {}, value, "application/json"};
            if (fault == "invalid-secret") secret.contentType = "text/plain";
            if (fault == "oversize") secret.value = QByteArray(8193, 'x');
            output = {QVariant::fromValue(secret)};
        } else if (method == "Delete") { value.clear(); output = {path(fault == "delete-prompt" ? "/org/freedesktop/secrets/prompt/test" : "/")}; }
        else if (method != "Close") return false;
        bus.send(message.createReply(output)); return true;
    }
};

class CredentialStoreTest final : public QObject {
    Q_OBJECT
    QProcess service;
    void fault(const QString &name) {
        auto request = QDBusMessage::createMethodCall("org.freedesktop.secrets", "/org/freedesktop/secrets", "org.sableos.Test", "Fault");
        request << name;
        QCOMPARE(QDBusConnection::sessionBus().call(request, QDBus::Block, 2000).type(), QDBusMessage::ReplyMessage);
    }
private slots:
    void initTestCase() {
        service.start(QCoreApplication::applicationFilePath(), {"--fake-service"});
        QVERIFY(service.waitForStarted()); QVERIFY(service.waitForReadyRead());
        QCOMPARE(service.readAllStandardOutput().trimmed(), QByteArray("READY"));
    }
    void cleanupTestCase() { service.kill(); QVERIFY(service.waitForFinished()); }
    void init() { fault(""); }
    void roundTripAndDisconnectPolicy() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        SecretServiceStore store(directory.filePath("policy"));
        QCOMPARE(store.load().status, CredentialStore::Status::Missing);
        QCOMPARE(store.probe().status, CredentialStore::Status::Ready);
        const QByteArray bytes("{\"synthetic\":\"private-credential\"}");
        QCOMPARE(store.save(bytes).status, CredentialStore::Status::Ready);
        QCOMPARE(store.load().value, bytes);
        QFile policy(directory.filePath("policy")); QVERIFY(policy.open(QIODevice::ReadOnly));
        QCOMPARE(policy.readAll(), QByteArray("1\n")); policy.close();
        QVERIFY(!(QFile::permissions(policy.fileName()) & (QFileDevice::ReadGroup | QFileDevice::ReadOther)));
        QCOMPARE(store.remove().status, CredentialStore::Status::Ready);
        QCOMPARE(store.load().status, CredentialStore::Status::Missing);
    }
    void faultsAreClosed_data() {
        QTest::addColumn<QString>("name");
        for (const auto *name : {"service", "session", "read", "duplicate", "locked", "invalid-secret", "oversize"}) QTest::newRow(name) << QString::fromLatin1(name);
    }
    void faultsAreClosed() {
        QFETCH(QString, name);
        QTemporaryDir directory; SecretServiceStore store(directory.filePath("policy"));
        QCOMPARE(store.save("synthetic credential").status, CredentialStore::Status::Ready);
        fault(name);
        const auto read = store.load(); QVERIFY(read.status != CredentialStore::Status::Ready); QVERIFY(read.value.isEmpty());
        fault(""); QCOMPARE(store.remove().status, CredentialStore::Status::Ready);
    }
    void writeAndCleanupFailures_data() {
        QTest::addColumn<QString>("name");
        for (const auto *name : {"no-collection", "invalid-lock", "locked", "session", "write", "prompt"}) QTest::newRow(name) << QString::fromLatin1(name);
    }
    void writeAndCleanupFailures() {
        QFETCH(QString, name);
        QTemporaryDir directory; SecretServiceStore store(directory.filePath("policy")); fault(name);
        QVERIFY(store.save("synthetic credential").status != CredentialStore::Status::Ready);
        QCOMPARE(store.load().status, CredentialStore::Status::Missing);
        fault(""); store.remove();
    }
    void failedDeleteStillDisablesAutomaticRestore() {
        QTemporaryDir directory; SecretServiceStore store(directory.filePath("policy"));
        for (const auto *mode : {"delete", "locked", "delete-prompt", "service"}) {
            fault(""); QCOMPARE(store.save("synthetic credential").status, CredentialStore::Status::Ready);
            fault(mode); QCOMPARE(store.remove().status, CredentialStore::Status::CleanupPending);
            fault(""); QCOMPARE(store.load().status, CredentialStore::Status::Missing);
        }
        store.remove();
    }
    void policyBoundsAndNoPlaintextFallback() {
        QTemporaryDir directory;
        SecretServiceStore store(directory.filePath("policy"));
        QCOMPARE(store.save({}).status, CredentialStore::Status::Invalid);
        QCOMPARE(store.save(QByteArray(8193, 'x')).status, CredentialStore::Status::Invalid);
        QFile file(directory.filePath("policy")); QVERIFY(file.open(QIODevice::WriteOnly)); file.write("invalid"); file.close();
        QCOMPARE(store.load().status, CredentialStore::Status::Missing);
        QVERIFY(QFile::link(file.fileName(), directory.filePath("link")));
        SecretServiceStore symlink(directory.filePath("link"));
        QCOMPARE(symlink.load().status, CredentialStore::Status::Missing);
        QVERIFY(symlink.save("synthetic credential").status != CredentialStore::Status::Ready);
        SecretServiceStore relative("relative-policy");
        QVERIFY(relative.save("synthetic credential").status != CredentialStore::Status::Ready);
        store.remove();
        QVERIFY(!SecretServiceStore::defaultPolicyFile().isEmpty());
    }
};
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    qDBusRegisterMetaType<KeyringSecret>(); qDBusRegisterMetaType<QMap<QString, QString>>(); qDBusRegisterMetaType<QList<QDBusObjectPath>>();
    if (argc == 2 && QByteArray(argv[1]) == "--fake-service") {
        FakeSecrets object;
        auto bus = QDBusConnection::sessionBus();
        if (!bus.registerService("org.freedesktop.secrets") || !bus.registerVirtualObject("/org/freedesktop/secrets", &object, QDBusConnection::SubPath)) return 2;
        fprintf(stdout, "READY\n"); fflush(stdout);
        return app.exec();
    }
    CredentialStoreTest test; return QTest::qExec(&test, argc, argv);
}
#include "credential_store_test.moc"
