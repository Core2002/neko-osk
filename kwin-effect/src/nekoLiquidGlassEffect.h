// SPDX-License-Identifier: GPL-3.0-or-later
//
// Adapted from liquid-de/liquid-glass-kwin-effect-dock-demo
// https://github.com/liquid-de/liquid-glass-kwin-effect-dock-demo
// (GPL-2.0-or-later). This adaptation is distributed under
// GPL-3.0-or-later; see kwin-effect/LICENSE.
#pragma once

#include "effect/effect.h"
#include "opengl/glutils.h"

#include <QColor>
#include <QByteArray>
#include <QRectF>
#include <QSizeF>
#include <QStringList>
#include <QTimer>
#include <QVector>

#include <chrono>

#include <memory>
#include <unordered_map>

namespace KWin
{

class BackgroundEffectItem;

class NekoLiquidGlassEffect : public Effect
{
    Q_OBJECT

public:
    NekoLiquidGlassEffect();
    ~NekoLiquidGlassEffect() override;

    static bool supported();

    void reconfigure(ReconfigureFlags flags) override;
    void prePaintScreen(ScreenPrePaintData &data) override;
    void postPaintScreen() override;
    void prePaintWindow(RenderView *view, EffectWindow *w, WindowPrePaintData &data) override;
    bool paintWindow(const RenderTarget &renderTarget, const RenderViewport &viewport, EffectWindow *w, int mask, const Region &deviceRegion, WindowPaintData &data) override;
    bool drawWindow(const RenderTarget &renderTarget, const RenderViewport &viewport, EffectWindow *w, int mask, const Region &deviceRegion, WindowPaintData &data) override;
    bool isActive() const override;

    // Run just before the built-in blur (20) so we own the backdrop of our windows.
    int requestedEffectChainPosition() const override
    {
        return 19;
    }

private:
    struct RenderData
    {
        std::unique_ptr<GLTexture> texture; // unmodified backdrop behind the window, device pixels
        std::unique_ptr<GLFramebuffer> framebuffer;
    };

    struct WindowData
    {
        std::unique_ptr<BackgroundEffectItem> item; // makes the scene repaint us when anything below changes
        std::unordered_map<RenderView *, RenderData> render;

        // Dodge ("hide when a window overlaps") state. 0 = fully shown, 1 = fully hidden.
        qreal hideProgress = 0;
        bool wantHidden = false;
        bool hiddenByUs = false; // we called Window::setHidden(true)
        std::chrono::steady_clock::time_point lastTick;
    };

    bool matches(EffectWindow *w) const;
    void updateWindow(EffectWindow *w);
    void slotWindowAdded(EffectWindow *w);
    void slotWindowDeleted(EffectWindow *w);
    void slotViewRemoved(RenderView *view);
    void reloadKeyGeometry();
    bool keyGeometryMatches(EffectWindow *w) const;
    void sampleContrast(GLTexture *texture, qreal scale);
    void scheduleDodgeCheck();
    void updateDodge();
    bool overlapsDock(EffectWindow *dock) const;
    void setDockHidden(EffectWindow *dock, WindowData &data, bool hidden);
    bool isAnimating(const WindowData &data) const;
    RectF glassRect(EffectWindow *w) const; // window-local
    void paintGlass(const RenderTarget &renderTarget, const RenderViewport &viewport, EffectWindow *w, WindowData &info, int mask, const Region &deviceRegion, const WindowPaintData &data);

    std::unique_ptr<GLShader> m_shader;
    struct
    {
        int mvp = -1;
        int box = -1;
        int texSize = -1;
        int radius = -1;
        int squircle = -1;
        int bezel = -1;
        int refraction = -1;
        int aberration = -1;
        int blurRadius = -1;
        int saturation = -1;
        int tint = -1;
        int highlight = -1;
        int opacity = -1;
    } m_loc;

    // Config ([Effect-neko-liquidglass] in kwinrc), logical pixels where applicable.
    QString m_matchCaption;
    QString m_matchClass;
    QString m_matchDockClass;
    qreal m_cornerRadius = 30; // <= 0: fully rounded ends (pill)
    qreal m_squircle = 2; // corner superellipse exponent; 2 = circular, ~4-5 = macOS-like continuous corners
    qreal m_bezelWidth = 160;
    qreal m_refraction = 32;
    qreal m_aberration = 0.12;
    qreal m_blurRadius = 0.3;
    qreal m_saturation = 1.08;
    QColor m_tint = QColor(255, 255, 255, 10);
    qreal m_highlight = 0.35;
    qreal m_shapeInsetTop = 0; // transparent strip at the top that isn't glass (e.g. room for magnified icons)
    qreal m_shapeInsetBottom = 0; // transparent strip at the bottom of the window that isn't glass (e.g. a gap above the screen edge)
    bool m_keyGlassEnabled = true;
    qreal m_keyBezelWidth = 16;
    qreal m_keyRefraction = 5;
    bool m_dodgeWindows = false;
    QStringList m_dodgeIgnore; // window captions that never hide the dock (e.g. a fake wallpaper)
    std::chrono::milliseconds m_hideDuration{280};
    bool m_dodgeCheckPending = false;

    RenderView *m_currentView = nullptr;
    std::unordered_map<EffectWindow *, WindowData> m_windows;

    QVector<QRectF> m_keyRects; // logical window coordinates
    QVector<qreal> m_keyRadii;
    QSizeF m_keyWindowSize;
    QByteArray m_keyGeometryCache;
    bool m_keyGeometryLoaded = false;
    QString m_keyGeometryGeneration;
    QVector<QRectF> m_contrastRects;
    QVector<int> m_contrastModes;
    QByteArray m_contrastFeedbackCache;
    std::chrono::steady_clock::time_point m_lastContrastSample;
    QTimer m_keyGeometryTimer;
};

} // namespace KWin
