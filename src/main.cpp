// SPDX-License-Identifier: Apache-2.0
#include "HealthModel.h"
#include <QCommandLineParser>
#include <QFile>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlError>
#include <QQuickStyle>
#include <QTimer>
#include <QVariant>
#include <QWindow>
#include <cstdio>

int main(int argc, char *argv[]) {
    if (argc == 2 && QByteArray(argv[1]) == "--check-keyring") {
        QCoreApplication core(argc, argv);
        SecretServiceStore store;
        const bool ready = store.probe().status == CredentialStore::Status::Ready;
        fprintf(stdout, "%s\n", ready ? "KEYRING_READY" : "KEYRING_LOCKED_OR_UNAVAILABLE");
        return ready ? 0 : 3;
    }
    QGuiApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("Sable Health"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.4.1"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption smoke(QStringLiteral("smoke-test"), QStringLiteral("Exit after QML load and event loop."));
    const QCommandLineOption size(QStringLiteral("size"), QStringLiteral("Test viewport WIDTHxHEIGHT."), QStringLiteral("size"));
    parser.addOption(smoke);
    parser.addOption(size);
    const QCommandLineOption session(QStringLiteral("google-health-session"),
        QStringLiteral("Read a single approved access token from stdin; developer session only."));
    parser.addOption(session);
    parser.process(app);
    app.setProperty("sablehealthSmoke", parser.isSet(smoke));
    if (parser.isSet(session)) {
        if (parser.isSet(smoke))
            return 2;
        QFile input;
        if (!input.open(stdin, QIODevice::ReadOnly))
            return 2;
        auto token = input.read(4097);
        if (!GoogleHealth::validToken(token))
            return 2;
        HealthModel::seedSession(GoogleHealth::fetchSession(QDate::currentDate(), token));
        token.fill('\0');
    }

    QQmlApplicationEngine engine;
    bool qmlWarning = false;
    QObject::connect(&engine, &QQmlEngine::warnings, &app,
                     [&qmlWarning](const QList<QQmlError> &warnings) {
                         qmlWarning = qmlWarning || !warnings.isEmpty();
                     });
    engine.load(QUrl(QStringLiteral("qrc:/qt/qml/Sable/Health/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return 1;
    if (parser.isSet(size)) {
        const auto dimensions = parser.value(size).split(QLatin1Char('x'));
        bool widthOk = false;
        bool heightOk = false;
        if (dimensions.size() != 2)
            return 2;
        const int width = dimensions.at(0).toInt(&widthOk);
        const int height = dimensions.at(1).toInt(&heightOk);
        auto *window = qobject_cast<QWindow *>(engine.rootObjects().first());
        if (!widthOk || !heightOk || width < 240 || height < 240 || width > 4096 || height > 4096 || !window)
            return 2;
        window->resize(width, height);
    }
    if (parser.isSet(smoke)) {
        auto *view = engine.rootObjects().first()->findChild<QObject *>(QStringLiteral("healthApp"));
        if (!view)
            return 1;
        auto *timer = new QTimer(&app);
        QObject::connect(timer, &QTimer::timeout, &app,
                         [&app, &qmlWarning, view, timer, step = 0]() mutable {
                             if (step == 10) {
                                 timer->stop();
                                 app.exit(qmlWarning ? 1 : 0);
                                 return;
                             }
                             QVariant result;
                             const bool invoked = QMetaObject::invokeMethod(
                                 view, "smokeStep", Q_RETURN_ARG(QVariant, result),
                                 Q_ARG(QVariant, QVariant(step)));
                             if (!invoked || !result.toBool()) {
                                 timer->stop();
                                 app.exit(1);
                                 return;
                             }
                             ++step;
                         });
        timer->start(100);
    }
    return app.exec();
}
