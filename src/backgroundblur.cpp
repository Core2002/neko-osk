// SPDX-License-Identifier: MIT
#include "backgroundblur.h"

#include "protocols/ext-background-effect-client-protocol.h"

#include <QGuiApplication>
#include <QPlatformSurfaceEvent>
#include <QTimer>
#include <QWindow>

#include <cmath>
#include <cstring>

#include <qguiapplication_platform.h>
#include <qpa/qplatformwindow_p.h>
#include <wayland-client.h>

BackgroundBlur::BackgroundBlur(QWindow *window, int radius, QObject *parent)
    : QObject(parent)
    , m_window(window)
    , m_radius(radius)
{
    if (m_window) {
        m_window->installEventFilter(this);
        connect(m_window, &QWindow::widthChanged, this, &BackgroundBlur::updateRegion);
        connect(m_window, &QWindow::heightChanged, this, &BackgroundBlur::updateRegion);
    }
}

BackgroundBlur::~BackgroundBlur()
{
    detachSurface();
    if (m_registry) {
        wl_registry_destroy(m_registry);
        m_registry = nullptr;
    }
}

void BackgroundBlur::initialize()
{
    if (m_initialized || !m_window) {
        return;
    }
    m_initialized = true;

    // KWin's client blur protocol only exposes on/off, not a blur radius.
    // The default is clear glass so background text remains visible through
    // the translucent surface; KWin blur is opt-in for a frosted look.
    if (qEnvironmentVariable("NEKO_OSK_ENABLE_BLUR") != QLatin1String("1")) {
        return;
    }

    auto *native = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
    if (!native) {
        return;
    }
    m_display = native->display();
    m_compositor = native->compositor();
    if (!m_display || !m_compositor) {
        return;
    }

    m_registry = wl_display_get_registry(m_display);
    static const wl_registry_listener registryListener = {
        &BackgroundBlur::registryGlobal,
        &BackgroundBlur::registryGlobalRemove,
    };
    wl_registry_add_listener(m_registry, &registryListener, this);
    wl_display_roundtrip(m_display);
}

void BackgroundBlur::registryGlobal(void *data, wl_registry *registry, std::uint32_t name,
                                    const char *interface, std::uint32_t version)
{
    Q_UNUSED(version)
    auto *self = static_cast<BackgroundBlur *>(data);
    if (std::strcmp(interface, ext_background_effect_manager_v1_interface.name) != 0) {
        return;
    }

    self->m_manager = static_cast<ext_background_effect_manager_v1 *>(
        wl_registry_bind(registry, name, &ext_background_effect_manager_v1_interface, 1));
    static const ext_background_effect_manager_v1_listener managerListener = {
        &BackgroundBlur::capabilities,
    };
    ext_background_effect_manager_v1_add_listener(self->m_manager, &managerListener, self);
}

void BackgroundBlur::registryGlobalRemove(void *, wl_registry *, std::uint32_t)
{
    // KWin keeps ext_background_effect_manager_v1 around for the whole session.
}

void BackgroundBlur::capabilities(void *data, ext_background_effect_manager_v1 *, std::uint32_t flags)
{
    auto *self = static_cast<BackgroundBlur *>(data);
    self->m_blurAvailable = flags & EXT_BACKGROUND_EFFECT_MANAGER_V1_CAPABILITY_BLUR;
    if (self->m_blurAvailable) {
        self->attachSurface();
    }
}

wl_surface *BackgroundBlur::currentSurface() const
{
    if (!m_window) {
        return nullptr;
    }
    auto *nativeWindow = m_window->nativeInterface<QNativeInterface::Private::QWaylandWindow>();
    return nativeWindow ? nativeWindow->surface() : nullptr;
}

QRegion BackgroundBlur::roundedRegion(const QSize &size, int radius)
{
    if (size.isEmpty()) {
        return {};
    }
    const int r = qBound(0, radius, qMin(size.width(), size.height()) / 2);
    if (r <= 0) {
        return QRegion(0, 0, size.width(), size.height());
    }

    QRegion region;
    region += QRect(0, r, size.width(), size.height() - 2 * r);
    for (int i = 0; i < r; ++i) {
        const double dy = r - i - 0.5;
        const int inset = r - static_cast<int>(std::sqrt(double(r * r) - dy * dy) + 0.5);
        region += QRect(inset, i, size.width() - 2 * inset, 1);
        region += QRect(inset, size.height() - 1 - i, size.width() - 2 * inset, 1);
    }
    return region;
}

void BackgroundBlur::updateRegion()
{
    if (!m_window) {
        return;
    }
    m_region = roundedRegion(QSize(m_window->width(), m_window->height()), m_radius);
    if (m_effect) {
        applyRegion();
    }
}

void BackgroundBlur::applyRegion()
{
    if (!m_effect || !m_compositor || m_region.isEmpty()) {
        return;
    }

    wl_region *region = wl_compositor_create_region(m_compositor);
    for (const QRect &rect : m_region) {
        wl_region_add(region, rect.x(), rect.y(), rect.width(), rect.height());
    }
    ext_background_effect_surface_v1_set_blur_region(m_effect, region);
    wl_region_destroy(region);

    // The blur region takes effect on the next surface commit.  Ask Qt to
    // paint a frame so we do not have to touch the surface commit sequence
    // that belongs to Qt's Wayland backend.
    if (m_window) {
        m_window->requestUpdate();
    }
}

void BackgroundBlur::attachSurface()
{
    if (!m_window || !m_manager || !m_blurAvailable) {
        return;
    }

    wl_surface *surface = currentSurface();
    if (!surface) {
        return;
    }
    if (m_effect && m_effectSurface == surface) {
        applyRegion();
        return;
    }
    if (m_effect) {
        detachSurface();
    }

    m_effect = ext_background_effect_manager_v1_get_background_effect(m_manager, surface);
    m_effectSurface = surface;
    updateRegion();
}

void BackgroundBlur::detachSurface()
{
    if (!m_effect) {
        return;
    }
    ext_background_effect_surface_v1_destroy(m_effect);
    m_effect = nullptr;
    m_effectSurface = nullptr;
    if (m_window) {
        m_window->requestUpdate();
    }
}

bool BackgroundBlur::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_window && event->type() == QEvent::PlatformSurface) {
        auto *surfaceEvent = static_cast<QPlatformSurfaceEvent *>(event);
        if (surfaceEvent->surfaceEventType() == QPlatformSurfaceEvent::SurfaceAboutToBeDestroyed) {
            detachSurface();
        } else if (surfaceEvent->surfaceEventType() == QPlatformSurfaceEvent::SurfaceCreated) {
            QTimer::singleShot(0, this, [this]() { attachSurface(); });
        }
    }
    return QObject::eventFilter(watched, event);
}
