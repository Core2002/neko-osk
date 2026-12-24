// SPDX-License-Identifier: MIT
#pragma once

#include <QObject>
#include <QQueue>
#include <QTimer>
#include <cstdint>

struct wl_display;
struct wl_registry;
struct org_kde_kwin_fake_input;

// Sends evdev key presses to the focused window through KWin's
// org_kde_kwin_fake_input protocol.  The events travel through KWin's normal
// input pipeline, so fcitx5 and other input methods see them exactly like a
// physical keyboard.
class KeyInjector : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool available READ available CONSTANT)

public:
    explicit KeyInjector(QObject *parent = nullptr);
    ~KeyInjector() override;

    bool available() const { return m_fake != nullptr; }

    // modifiers bits: 1 = Shift, 2 = Ctrl, 4 = Alt, 8 = Meta.
    Q_INVOKABLE void tapKey(int keyCode, int modifiers);

private:
    struct Action {
        int code;
        int modifiers;
    };

    void connectToCompositor();
    void startNext();
    void finishCurrent();
    void releaseActive();
    void sendKey(std::uint32_t code, bool down);

    static void registryGlobal(void *data, wl_registry *registry, std::uint32_t name,
                               const char *interface, std::uint32_t version);
    static void registryGlobalRemove(void *data, wl_registry *registry, std::uint32_t name);

    wl_display *m_display = nullptr;
    wl_registry *m_registry = nullptr;
    org_kde_kwin_fake_input *m_fake = nullptr;
    std::uint32_t m_fakeVersion = 0;

    QQueue<Action> m_queue;
    QTimer m_holdTimer;
    int m_activeCode = -1;
    int m_activeModifiers = 0;
    bool m_busy = false;
};
