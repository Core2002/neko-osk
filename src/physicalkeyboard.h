// SPDX-License-Identifier: MIT
#pragma once

#include <QObject>
#include <QStringList>
#include <QTimer>

struct _XDisplay;

// Polls the physical keyboard's lock LEDs and the XWayland XKB modifier
// state so that Caps Lock, Shift, Num Lock and Scroll Lock indicators on the
// on-screen keyboard follow the real keyboard.
class PhysicalKeyboardState : public QObject
{
    Q_OBJECT

public:
    explicit PhysicalKeyboardState(QObject *parent = nullptr);
    ~PhysicalKeyboardState() override;

    bool shiftHeld() const { return m_shiftHeld; }
    bool capsLocked() const { return m_capsLocked; }
    bool numLocked() const { return m_numLocked; }
    bool scrollLocked() const { return m_scrollLocked; }

signals:
    void stateChanged();

private:
    void poll();
    void refreshLedPaths();
    void openDisplay();
    void closeDisplay();
    bool anyLedOn(const QStringList &paths) const;

    _XDisplay *m_display = nullptr;
    QTimer m_timer;
    int m_pollCount = 0;
    int m_shiftCandidateCount = 0;

    QStringList m_capsLeds;
    QStringList m_numLeds;
    QStringList m_scrollLeds;

    bool m_shiftHeld = false;
    bool m_capsLocked = false;
    bool m_numLocked = false;
    bool m_scrollLocked = false;
};
