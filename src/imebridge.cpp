// SPDX-License-Identifier: MIT
#include "imebridge.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QTimer>

namespace
{
constexpr auto kService = "org.fcitx.Fcitx5";
constexpr auto kPath = "/controller";
constexpr auto kInterface = "org.fcitx.Fcitx.Controller1";
} // namespace

ImeBridge::ImeBridge(QObject *parent)
    : QObject(parent)
{
    m_pollTimer.setInterval(1800);
    connect(&m_pollTimer, &QTimer::timeout, this, &ImeBridge::poll);
    m_pollTimer.start();
    QTimer::singleShot(0, this, &ImeBridge::poll);
}

bool ImeBridge::serviceRegistered() const
{
    auto *iface = QDBusConnection::sessionBus().interface();
    return iface && iface->isServiceRegistered(QString::fromLatin1(kService));
}

void ImeBridge::setState(int state)
{
    if (state != 1 && state != 2) {
        state = -1;
    }
    if (m_state == state) {
        return;
    }
    m_state = state;
    emit stateChanged();
}

void ImeBridge::poll()
{
    if (m_stateCallPending) {
        return;
    }
    if (!serviceRegistered()) {
        setState(-1);
        return;
    }

    const QDBusMessage message = QDBusMessage::createMethodCall(
        QString::fromLatin1(kService),
        QString::fromLatin1(kPath),
        QString::fromLatin1(kInterface),
        QStringLiteral("State"));
    const QDBusPendingCall call = QDBusConnection::sessionBus().asyncCall(message, 1200);
    auto *watcher = new QDBusPendingCallWatcher(call, this);
    m_stateCallPending = true;

    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher]() {
        m_stateCallPending = false;
        const QDBusPendingReply<int> reply = *watcher;
        watcher->deleteLater();
        if (reply.isError()) {
            setState(-1);
            return;
        }
        setState(reply.value());
    });
}

void ImeBridge::toggle()
{
    if (!serviceRegistered()) {
        setState(-1);
        return;
    }
    if (m_toggleCallPending) {
        return;
    }

    const QDBusMessage message = QDBusMessage::createMethodCall(
        QString::fromLatin1(kService),
        QString::fromLatin1(kPath),
        QString::fromLatin1(kInterface),
        QStringLiteral("Toggle"));
    const QDBusPendingCall call = QDBusConnection::sessionBus().asyncCall(message, 1200);
    auto *watcher = new QDBusPendingCallWatcher(call, this);
    m_toggleCallPending = true;

    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher]() {
        m_toggleCallPending = false;
        const QDBusPendingReply<> reply = *watcher;
        watcher->deleteLater();
        if (reply.isError()) {
            setState(-1);
            return;
        }
        // Give fcitx5 a moment to update its state, then refresh the indicator.
        QTimer::singleShot(90, this, &ImeBridge::poll);
        QTimer::singleShot(320, this, &ImeBridge::poll);
    });
}
