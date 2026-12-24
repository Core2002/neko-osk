// SPDX-License-Identifier: MIT
#pragma once

#include <QObject>
#include <QTimer>

// Tracks fcitx5's active/inactive state and asks it to toggle between the
// English keyboard and the configured Chinese input method.  This only uses
// the standard org.fcitx.Fcitx.Controller1 D-Bus interface and never alters
// fcitx5's configuration or starts it when it is not already running.
class ImeBridge : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int state READ state NOTIFY stateChanged)
    Q_PROPERTY(bool active READ active NOTIFY stateChanged)
    Q_PROPERTY(bool available READ available NOTIFY stateChanged)

public:
    explicit ImeBridge(QObject *parent = nullptr);

    // -1 = fcitx5 unavailable / not running, 1 = English (inactive), 2 = active IME.
    int state() const { return m_state; }
    bool active() const { return m_state == 2; }
    bool available() const { return m_state > 0; }

    Q_INVOKABLE void toggle();

public slots:
    void poll();

signals:
    void stateChanged();

private:
    void setState(int state);
    bool serviceRegistered() const;

    QTimer m_pollTimer;
    int m_state = -1;
    bool m_stateCallPending = false;
    bool m_toggleCallPending = false;
};
