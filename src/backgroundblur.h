// SPDX-License-Identifier: MIT
#pragma once

#include <QObject>
#include <QPointer>
#include <QRegion>

#include <cstdint>

struct wl_compositor;
struct wl_display;
struct wl_registry;
struct wl_surface;
struct ext_background_effect_manager_v1;
struct ext_background_effect_surface_v1;

class QWindow;

// Requests real backdrop blur through the compositor's
// ext_background_effect_v1 implementation (KWin 6.7+).  This is what makes
// the glass look like glass instead of a flat translucent layer.
class BackgroundBlur : public QObject
{
    Q_OBJECT

public:
    explicit BackgroundBlur(QWindow *window, int radius, QObject *parent = nullptr);
    ~BackgroundBlur() override;

    void initialize();
    void attachSurface();
    void detachSurface();
    bool isBlurAvailable() const { return m_blurAvailable; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void applyRegion();
    void updateRegion();
    wl_surface *currentSurface() const;

    static QRegion roundedRegion(const QSize &size, int radius);
    static void registryGlobal(void *data, wl_registry *registry, std::uint32_t name,
                               const char *interface, std::uint32_t version);
    static void registryGlobalRemove(void *data, wl_registry *registry, std::uint32_t name);
    static void capabilities(void *data, ext_background_effect_manager_v1 *manager,
                             std::uint32_t flags);

    QPointer<QWindow> m_window;
    wl_display *m_display = nullptr;
    wl_compositor *m_compositor = nullptr;
    wl_registry *m_registry = nullptr;
    ext_background_effect_manager_v1 *m_manager = nullptr;
    ext_background_effect_surface_v1 *m_effect = nullptr;
    wl_surface *m_effectSurface = nullptr;
    QRegion m_region;
    int m_radius = 30;
    bool m_initialized = false;
    bool m_blurAvailable = false;
};
