// SPDX-License-Identifier: MIT
#include "keyinjector.h"

#include "protocols/fake-input-client-protocol.h"

#include <QDebug>

#include <algorithm>
#include <cstring>
#include <iterator>
#include <wayland-client.h>

namespace
{
struct ModifierDef {
    int bit;
    std::uint32_t code;
};

// Press order: Ctrl, Alt, Meta, Shift.  Release order is reversed.
constexpr ModifierDef kModifierDefs[] = {
    {2, 29},  // KEY_LEFTCTRL
    {4, 56},  // KEY_LEFTALT
    {8, 125}, // KEY_LEFTMETA
    {1, 42},  // KEY_LEFTSHIFT
};
} // namespace

KeyInjector::KeyInjector(QObject *parent)
    : QObject(parent)
{
    m_holdTimer.setSingleShot(true);
    connect(&m_holdTimer, &QTimer::timeout, this, &KeyInjector::finishCurrent);
    connectToCompositor();
}

KeyInjector::~KeyInjector()
{
    m_holdTimer.stop();
    if (!m_display) {
        return;
    }

    if (m_fake) {
        releaseActive();
        if (m_fakeVersion >= 5) {
            org_kde_kwin_fake_input_destroy(m_fake);
        }
        m_fake = nullptr;
    }
    if (m_registry) {
        wl_registry_destroy(m_registry);
        m_registry = nullptr;
    }
    wl_display_flush(m_display);
    wl_display_disconnect(m_display);
    m_display = nullptr;
}

void KeyInjector::connectToCompositor()
{
    m_display = wl_display_connect(nullptr);
    if (!m_display) {
        qWarning() << "Neko OSK: cannot connect to Wayland; key injection is unavailable";
        return;
    }

    m_registry = wl_display_get_registry(m_display);
    static const wl_registry_listener listener = {
        &KeyInjector::registryGlobal,
        &KeyInjector::registryGlobalRemove,
    };
    wl_registry_add_listener(m_registry, &listener, this);

    if (wl_display_roundtrip(m_display) < 0) {
        qWarning() << "Neko OSK: Wayland roundtrip failed; key injection is unavailable";
        return;
    }

    if (!m_fake) {
        qWarning() << "Neko OSK: KWin fake-input protocol not available; key injection is disabled";
        return;
    }

    org_kde_kwin_fake_input_authenticate(
        m_fake,
        "Neko OSK",
        "On-screen keyboard: send key events to the currently focused window");
    wl_display_roundtrip(m_display);
    wl_display_flush(m_display);
}

void KeyInjector::registryGlobal(void *data, wl_registry *registry, std::uint32_t name,
                                 const char *interface, std::uint32_t version)
{
    auto *self = static_cast<KeyInjector *>(data);
    if (std::strcmp(interface, org_kde_kwin_fake_input_interface.name) != 0) {
        return;
    }
    if (version < 4) {
        qWarning() << "Neko OSK: fake-input protocol is too old for keyboard injection";
        return;
    }

    const std::uint32_t bindVersion = std::min<std::uint32_t>(version, 5);
    self->m_fake = static_cast<org_kde_kwin_fake_input *>(
        wl_registry_bind(registry, name, &org_kde_kwin_fake_input_interface, bindVersion));
    self->m_fakeVersion = bindVersion;
}

void KeyInjector::registryGlobalRemove(void *, wl_registry *, std::uint32_t)
{
    // The compositor is not expected to remove fake-input while it is running.
    // If it does, the Wayland connection itself is about to go away.
}

void KeyInjector::sendKey(std::uint32_t code, bool down)
{
    if (!m_fake) {
        return;
    }
    org_kde_kwin_fake_input_keyboard_key(m_fake, code, down ? 1u : 0u);
}

void KeyInjector::tapKey(int keyCode, int modifiers)
{
    if (!m_fake || keyCode <= 0 || keyCode > 255) {
        return;
    }

    m_queue.enqueue({keyCode, modifiers});
    if (!m_busy) {
        startNext();
    }
}

void KeyInjector::startNext()
{
    if (m_busy || !m_fake || m_queue.isEmpty()) {
        return;
    }

    const Action action = m_queue.dequeue();
    m_busy = true;
    m_activeCode = action.code;
    m_activeModifiers = action.modifiers;

    // Hold modifiers for a few milliseconds.  Some applications (Chromium,
    // for example) ignore the shortcut if key and modifier are pressed or
    // released in the same frame.
    for (const ModifierDef &mod : kModifierDefs) {
        if (action.modifiers & mod.bit) {
            sendKey(mod.code, true);
        }
    }
    sendKey(static_cast<std::uint32_t>(action.code), true);
    wl_display_flush(m_display);
    m_holdTimer.start(20);
}

void KeyInjector::releaseActive()
{
    if (!m_fake || m_activeCode < 0) {
        return;
    }

    sendKey(static_cast<std::uint32_t>(m_activeCode), false);
    for (auto it = std::rbegin(kModifierDefs); it != std::rend(kModifierDefs); ++it) {
        if (m_activeModifiers & it->bit) {
            sendKey(it->code, false);
        }
    }
    wl_display_flush(m_display);
    m_activeCode = -1;
    m_activeModifiers = 0;
}

void KeyInjector::finishCurrent()
{
    m_holdTimer.stop();
    releaseActive();

    if (!m_queue.isEmpty()) {
        m_busy = false;
        startNext();
    } else {
        m_busy = false;
    }
}
