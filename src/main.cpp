// SPDX-License-Identifier: MIT
#include "appcontroller.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QIcon>
#include <QLocalServer>
#include <QLocalSocket>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QUrl>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include <unistd.h>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("Neko"));
    QCoreApplication::setApplicationName(QStringLiteral("Neko OSK"));
    QCoreApplication::setApplicationVersion(QStringLiteral("1.3.0"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Neko 软键盘"));
    QGuiApplication::setDesktopFileName(QStringLiteral("neko-osk"));
    app.setQuitOnLastWindowClosed(false);
    app.setWindowIcon(QIcon(QStringLiteral(":/assets/neko-osk-128.png")));

    // The interface is static glass: KWin does the real backdrop blur and the
    // contents only change on hover/press.  The software Qt Quick renderer is
    // visually identical here and saves roughly half the memory (and avoids
    // llvmpipe threads), which matters on the modest hardware this keyboard is
    // intended for.
    QQuickWindow::setSceneGraphBackend(QStringLiteral("software"));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("Neko 软键盘：Apple Liquid Glass 风格、停靠在任务栏上方的 Wayland 软键盘"));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.process(app);

    QString socketDir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (socketDir.isEmpty()) {
        socketDir = QDir::tempPath();
    }
    const QString socketPath = socketDir + QStringLiteral("/neko-osk-%1.sock").arg(getuid());

    QLocalSocket probe;
    probe.connectToServer(socketPath, QIODevice::WriteOnly);
    if (probe.waitForConnected(250)) {
        probe.write("show\n");
        probe.flush();
        probe.waitForBytesWritten(250);
        probe.disconnectFromServer();
        return 0;
    }
    QLocalServer::removeServer(socketPath);

    QLocalServer server;
    if (!server.listen(socketPath)) {
        qWarning() << "Neko OSK: cannot listen on single-instance socket" << socketPath
                   << server.errorString();
    }

    // The controller must outlive the QML engine. If the engine is destroyed
    // after the controller, its bindings evaluate with backend == null during
    // teardown and flood the log with "Cannot read property ... of null".
    AppController controller;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("backend"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));
    if (engine.rootObjects().isEmpty()) {
        qCritical() << "Neko OSK: failed to load the QML interface";
        return 1;
    }

    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
    if (!window) {
        qCritical() << "Neko OSK: the QML root object is not a window";
        return 1;
    }
    controller.attachWindow(window);

    QObject::connect(&server, &QLocalServer::newConnection, &app, [&server, &controller]() {
        while (QLocalSocket *client = server.nextPendingConnection()) {
            QObject::connect(client, &QLocalSocket::disconnected, client, &QObject::deleteLater);
            if (!client->bytesAvailable()) {
                client->waitForReadyRead(300);
            }
            const QByteArray message = client->readAll().trimmed();
            if (message.contains("toggle")) {
                controller.toggleWindowVisibility();
            } else {
                controller.showWindow();
            }
            client->disconnectFromServer();
        }
    });

    return app.exec();
}
