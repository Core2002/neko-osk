// SPDX-License-Identifier: MIT
#include "physicalkeyboard.h"

#include <QDir>
#include <QFile>

#include <X11/XKBlib.h>
#include <X11/Xlib.h>

namespace
{
constexpr int kPollIntervalMs = 50;
constexpr int kLedRefreshPolls = 200;
constexpr int kDisplayRetryPolls = 100;

// A soft Shift + key tap holds the injected Shift modifier for only ~20 ms.
// Requiring two consecutive polls before reporting Shift as held prevents
// that short injection from flashing the on-screen Shift key.
constexpr int kShiftActivationSamples = 2;
}

PhysicalKeyboardState::PhysicalKeyboardState(QObject *parent)
    : QObject(parent)
{
    refreshLedPaths();
    openDisplay();

    m_timer.setInterval(kPollIntervalMs);
    connect(&m_timer, &QTimer::timeout, this, &PhysicalKeyboardState::poll);
    m_timer.start();
    poll();
}

PhysicalKeyboardState::~PhysicalKeyboardState()
{
    m_timer.stop();
    closeDisplay();
}

void PhysicalKeyboardState::openDisplay()
{
    if (m_display || qEnvironmentVariableIsEmpty("DISPLAY")) {
        return;
    }
    m_display = XOpenDisplay(nullptr);
}

void PhysicalKeyboardState::closeDisplay()
{
    if (m_display) {
        XCloseDisplay(m_display);
        m_display = nullptr;
    }
}

void PhysicalKeyboardState::refreshLedPaths()
{
    m_capsLeds.clear();
    m_numLeds.clear();
    m_scrollLeds.clear();

    const QDir ledsDir(QStringLiteral("/sys/class/leds"));
    const QStringList entries = ledsDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &entry : entries) {
        QStringList *target = nullptr;
        if (entry.endsWith(QLatin1String("::capslock"))) {
            target = &m_capsLeds;
        } else if (entry.endsWith(QLatin1String("::numlock"))) {
            target = &m_numLeds;
        } else if (entry.endsWith(QLatin1String("::scrolllock"))) {
            target = &m_scrollLeds;
        }
        if (target) {
            target->append(ledsDir.filePath(entry + QStringLiteral("/brightness")));
        }
    }
}

bool PhysicalKeyboardState::anyLedOn(const QStringList &paths) const
{
    for (const QString &path : paths) {
        QFile file(path);
        if (file.open(QIODevice::ReadOnly)) {
            if (file.readAll().trimmed() != QByteArrayLiteral("0")) {
                return true;
            }
        }
    }
    return false;
}

void PhysicalKeyboardState::poll()
{
    ++m_pollCount;
    if (m_pollCount % kLedRefreshPolls == 0) {
        refreshLedPaths();
    }
    if (!m_display && m_pollCount % kDisplayRetryPolls == 0) {
        openDisplay();
    }

    bool haveXkb = false;
    XkbStateRec xkbState {};
    if (m_display) {
        if (XkbGetState(m_display, XkbUseCoreKbd, &xkbState) == Success) {
            haveXkb = true;
        } else {
            closeDisplay();
        }
    }

    // KWin updates the kernel LED state for Caps/Num/Scroll Lock.  XKB is a
    // fallback for systems where those lock LEDs are not exposed.
    bool caps = anyLedOn(m_capsLeds);
    bool num = anyLedOn(m_numLeds);
    const bool scroll = anyLedOn(m_scrollLeds);
    if (m_capsLeds.isEmpty() && haveXkb) {
        caps = (xkbState.locked_mods & LockMask) != 0;
    }
    if (m_numLeds.isEmpty() && haveXkb) {
        num = (xkbState.locked_mods & Mod2Mask) != 0;
    }

    const bool rawShift = haveXkb && (xkbState.mods & ShiftMask);
    bool newShift = m_shiftHeld;
    if (!rawShift) {
        m_shiftCandidateCount = 0;
        newShift = false;
    } else if (!m_shiftHeld) {
        if (++m_shiftCandidateCount >= kShiftActivationSamples) {
            newShift = true;
            m_shiftCandidateCount = 0;
        }
    }

    const bool changed = newShift != m_shiftHeld
                         || caps != m_capsLocked
                         || num != m_numLocked
                         || scroll != m_scrollLocked;
    m_shiftHeld = newShift;
    m_capsLocked = caps;
    m_numLocked = num;
    m_scrollLocked = scroll;
    if (changed) {
        emit stateChanged();
    }
}
