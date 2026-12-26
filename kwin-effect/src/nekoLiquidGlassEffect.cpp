// SPDX-License-Identifier: GPL-3.0-or-later
//
// Adapted from liquid-de/liquid-glass-kwin-effect-dock-demo
// https://github.com/liquid-de/liquid-glass-kwin-effect-dock-demo
// (GPL-2.0-or-later). This adaptation is distributed under
// GPL-3.0-or-later; see kwin-effect/LICENSE.
//
// Liquid Glass: renders a refractive glass material behind matching windows.
// Structure follows KWin 6.8's built-in blur effect (src/plugins/blur/blur.cpp):
// the backdrop behind the window is copied out of the render target, then a
// shader draws it back with lens-like distortion before the window is painted.

#include "nekoLiquidGlassEffect.h"

#include "core/output.h"
#include "core/rendertarget.h"
#include "core/renderviewport.h"
#include "effect/effecthandler.h"
#include "effect/effectwindow.h"
#include "opengl/eglcontext.h"
#include "scene/backgroundeffectitem.h"
#include "scene/windowitem.h"
#include "window.h"

#include <KConfigGroup>
#include <KSharedConfig>

#include <QDir>
#include <QFile>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QLoggingCategory>
#include <QMatrix4x4>
#include <QPointer>
#include <QStandardPaths>
#include <QSaveFile>
#include <QTimer>

#include <algorithm>
#include <cmath>

Q_LOGGING_CATEGORY(NEKOLIQUIDGLASS, "kwin_effect_neko_liquidglass", QtInfoMsg)

static void ensureResources()
{
    Q_INIT_RESOURCE(neko_liquidglass);
}

static QString keyGeometryFilePath()
{
    QString runtimeDir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (runtimeDir.isEmpty()) {
        runtimeDir = QDir::tempPath();
    }
    return runtimeDir + QStringLiteral("/neko-osk-keys.json");
}

static QString contrastFeedbackFilePath()
{
    QString runtimeDir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (runtimeDir.isEmpty()) {
        runtimeDir = QDir::tempPath();
    }
    return runtimeDir + QStringLiteral("/neko-osk-contrast.json");
}

namespace KWin
{

NekoLiquidGlassEffect::NekoLiquidGlassEffect()
{
    ensureResources();

    m_shader = ShaderManager::instance()->generateShaderFromFile(ShaderTrait::MapTexture,
                                                                 QStringLiteral(":/effects/neko-liquidglass/shaders/glass.vert"),
                                                                 QStringLiteral(":/effects/neko-liquidglass/shaders/glass.frag"));
    if (!m_shader) {
        qCWarning(NEKOLIQUIDGLASS) << "Failed to compile the liquid glass shader";
        m_shader.reset();
        return;
    }
    m_loc.mvp = m_shader->uniformLocation("modelViewProjectionMatrix");
    m_loc.box = m_shader->uniformLocation("box");
    m_loc.texSize = m_shader->uniformLocation("texSize");
    m_loc.radius = m_shader->uniformLocation("radius");
    m_loc.squircle = m_shader->uniformLocation("squircle");
    m_loc.bezel = m_shader->uniformLocation("bezel");
    m_loc.refraction = m_shader->uniformLocation("refraction");
    m_loc.aberration = m_shader->uniformLocation("aberration");
    m_loc.blurRadius = m_shader->uniformLocation("blurRadius");
    m_loc.saturation = m_shader->uniformLocation("saturation");
    m_loc.tint = m_shader->uniformLocation("tint");
    m_loc.highlight = m_shader->uniformLocation("highlight");
    m_loc.opacity = m_shader->uniformLocation("opacity");

    reconfigure(ReconfigureAll);

    m_keyGeometryTimer.setInterval(500);
    connect(&m_keyGeometryTimer, &QTimer::timeout, this, &NekoLiquidGlassEffect::reloadKeyGeometry);
    m_keyGeometryTimer.start();
    reloadKeyGeometry();

    connect(effects, &EffectsHandler::windowAdded, this, &NekoLiquidGlassEffect::slotWindowAdded);
    connect(effects, &EffectsHandler::windowDeleted, this, &NekoLiquidGlassEffect::slotWindowDeleted);
    connect(effects, &EffectsHandler::viewRemoved, this, &NekoLiquidGlassEffect::slotViewRemoved);
    connect(effects, &EffectsHandler::windowClosed, this, &NekoLiquidGlassEffect::scheduleDodgeCheck);
    connect(effects, &EffectsHandler::desktopChanged, this, &NekoLiquidGlassEffect::scheduleDodgeCheck);
    connect(effects, &EffectsHandler::stackingOrderChanged, this, &NekoLiquidGlassEffect::scheduleDodgeCheck);

    const auto windows = effects->stackingOrder();
    for (EffectWindow *w : windows) {
        slotWindowAdded(w);
    }
    qCInfo(NEKOLIQUIDGLASS) << "Liquid glass effect loaded";
}

NekoLiquidGlassEffect::~NekoLiquidGlassEffect()
{
    // Never leave a dock hidden behind when the effect is unloaded.
    for (auto &[w, data] : m_windows) {
        if (data.hiddenByUs && w->window()) {
            w->window()->setHidden(false);
        }
    }
    effects->makeOpenGLContextCurrent();
    m_windows.clear();
}

bool NekoLiquidGlassEffect::supported()
{
    return effects->isOpenGLCompositing();
}

void NekoLiquidGlassEffect::reconfigure(ReconfigureFlags)
{
    const KConfigGroup cfg = effects->config()->group(QStringLiteral("Effect-neko-liquidglass"));
    m_matchCaption = cfg.readEntry("MatchCaption", QStringLiteral("Neko OSK"));
    m_matchClass = cfg.readEntry("MatchClass", QStringLiteral("neko-osk"));
    m_matchDockClass = cfg.readEntry("MatchDockClass", QString());
    m_cornerRadius = cfg.readEntry("CornerRadius", 30.0);
    m_squircle = std::clamp(cfg.readEntry("Squircle", 2.0), 2.0, 12.0);
    m_bezelWidth = cfg.readEntry("BezelWidth", 160.0);
    m_refraction = cfg.readEntry("Refraction", 32.0);
    m_aberration = cfg.readEntry("Aberration", 0.12);
    m_blurRadius = cfg.readEntry("BlurRadius", 0.3);
    m_saturation = cfg.readEntry("Saturation", 1.08);
    m_tint = cfg.readEntry("Tint", QColor(255, 255, 255, 10));
    m_highlight = cfg.readEntry("Highlight", 0.35);
    m_shapeInsetTop = std::max(0.0, cfg.readEntry("ShapeInsetTop", 0.0));
    m_shapeInsetBottom = std::max(0.0, cfg.readEntry("ShapeInsetBottom", 0.0));
    m_keyGlassEnabled = cfg.readEntry("KeyGlassEnabled", true);
    m_keyBezelWidth = std::max(0.0, cfg.readEntry("KeyBezelWidth", 16.0));
    m_keyRefraction = std::max(0.0, cfg.readEntry("KeyRefraction", 5.0));
    m_dodgeWindows = cfg.readEntry("DodgeWindows", false);
    m_dodgeIgnore = cfg.readEntry("DodgeIgnore", QStringList());
    m_hideDuration = std::chrono::milliseconds(std::max(1, cfg.readEntry("HideDuration", 280)));

    const auto windows = effects->stackingOrder();
    for (EffectWindow *w : windows) {
        updateWindow(w);
    }
    effects->addRepaintFull();
    scheduleDodgeCheck();
}

void NekoLiquidGlassEffect::reloadKeyGeometry()
{
    QFile file(keyGeometryFilePath());
    QByteArray bytes;
    if (file.open(QIODevice::ReadOnly)) {
        bytes = file.readAll();
    }
    if (bytes == m_keyGeometryCache) {
        return;
    }
    m_keyGeometryCache = bytes;
    m_keyRects.clear();
    m_keyRadii.clear();
    m_contrastRects.clear();
    m_contrastModes.clear();
    m_keyGeometryGeneration.clear();
    m_keyWindowSize = QSizeF();
    m_keyGeometryLoaded = false;
    m_contrastFeedbackCache.clear();
    m_lastContrastSample = {};

    if (!bytes.isEmpty()) {
        QJsonParseError error{};
        const QJsonDocument document = QJsonDocument::fromJson(bytes, &error);
        if (error.error == QJsonParseError::NoError && document.isObject()) {
            const QJsonObject root = document.object();
            const qreal width = root.value(QStringLiteral("width")).toDouble();
            const qreal height = root.value(QStringLiteral("height")).toDouble();
            if (width > 0 && height > 0) {
                m_keyGeometryGeneration = root.value(QStringLiteral("generation")).toString();
                const QJsonArray keys = root.value(QStringLiteral("keys")).toArray();
                for (const QJsonValue &value : keys) {
                    if (!value.isObject()) {
                        continue;
                    }
                    const QJsonObject key = value.toObject();
                    const qreal x = key.value(QStringLiteral("x")).toDouble();
                    const qreal y = key.value(QStringLiteral("y")).toDouble();
                    const qreal w = key.value(QStringLiteral("w")).toDouble();
                    const qreal h = key.value(QStringLiteral("h")).toDouble();
                    const qreal r = key.value(QStringLiteral("r")).toDouble();
                    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(w)
                        || !std::isfinite(h) || !std::isfinite(r) || w <= 0 || h <= 0) {
                        continue;
                    }
                    m_keyRects.append(QRectF(x, y, w, h));
                    m_keyRadii.append(std::max<qreal>(0.0, r));
                }
                const QJsonArray samples = root.value(QStringLiteral("samples")).toArray();
                for (const QJsonValue &value : samples) {
                    if (!value.isObject()) {
                        continue;
                    }
                    const QJsonObject sample = value.toObject();
                    const qreal x = sample.value(QStringLiteral("x")).toDouble();
                    const qreal y = sample.value(QStringLiteral("y")).toDouble();
                    const qreal w = sample.value(QStringLiteral("w")).toDouble();
                    const qreal h = sample.value(QStringLiteral("h")).toDouble();
                    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(w)
                        || !std::isfinite(h) || w <= 0 || h <= 0) {
                        continue;
                    }
                    m_contrastRects.append(QRectF(x, y, w, h));
                }
                m_contrastModes = QVector<int>(m_contrastRects.size(), -1);
                m_keyWindowSize = QSizeF(width, height);
                m_keyGeometryLoaded = true;
            }
        }
    }

    for (auto &[window, data] : m_windows) {
        window->addRepaintFull();
    }
}

bool NekoLiquidGlassEffect::keyGeometryMatches(EffectWindow *w) const
{
    if (!m_keyGeometryLoaded || m_keyRects.isEmpty()) {
        return false;
    }
    return qAbs(m_keyWindowSize.width() - w->width()) < 0.5
        && qAbs(m_keyWindowSize.height() - w->height()) < 0.5;
}

void NekoLiquidGlassEffect::sampleContrast(GLTexture *texture, qreal scale)
{
    if (!texture || m_contrastRects.isEmpty() || m_keyGeometryGeneration.isEmpty()) {
        return;
    }

    QImage image = texture->toImage();
    if (image.isNull()) {
        return;
    }
    if (image.format() != QImage::Format_RGB32) {
        image = image.convertToFormat(QImage::Format_RGB32);
    }
    if (image.width() < 2 || image.height() < 2) {
        return;
    }

    if (m_contrastModes.size() != m_contrastRects.size()) {
        m_contrastModes = QVector<int>(m_contrastRects.size(), -1);
    }

    for (int index = 0; index < m_contrastRects.size(); ++index) {
        const QRectF rect = m_contrastRects.at(index);
        const qreal left = std::clamp(rect.left() * scale, 0.0, qreal(image.width()));
        const qreal top = std::clamp(rect.top() * scale, 0.0, qreal(image.height()));
        const qreal right = std::clamp(rect.right() * scale, 0.0, qreal(image.width()));
        const qreal bottom = std::clamp(rect.bottom() * scale, 0.0, qreal(image.height()));
        if (right <= left || bottom <= top) {
            continue;
        }

        // A small grid catches a background that is light on one side and dark
        // on the other without touching every pixel of the keyboard. The
        // GLTexture image uses the GL row order, i.e. the first row is the
        // bottom of the window.
        constexpr int grid = 5;
        qreal luminanceSum = 0;
        int samples = 0;
        for (int gy = 0; gy < grid; ++gy) {
            const int y = std::clamp(
                int(top + (gy + 0.5) * (bottom - top) / grid), 0, image.height() - 1);
            for (int gx = 0; gx < grid; ++gx) {
                const int x = std::clamp(
                    int(left + (gx + 0.5) * (right - left) / grid), 0, image.width() - 1);
                const int sampleY = image.height() - 1 - y;
                const QRgb color = image.pixel(x, sampleY);
                luminanceSum += 0.2126 * qRed(color) + 0.7152 * qGreen(color)
                    + 0.0722 * qBlue(color);
                ++samples;
            }
        }
        if (samples == 0) {
            continue;
        }
        const qreal luminance = luminanceSum / (samples * 255.0);

        const int previous = m_contrastModes.at(index);
        int mode = previous;
        if (previous < 0) {
            mode = luminance < 0.5 ? 1 : 0;
        } else if (previous == 1 && luminance > 0.58) {
            mode = 0;
        } else if (previous == 0 && luminance < 0.42) {
            mode = 1;
        }
        m_contrastModes[index] = mode;
    }

    QJsonObject root;
    root.insert(QStringLiteral("generation"), m_keyGeometryGeneration);
    QJsonArray modes;
    for (int mode : m_contrastModes) {
        modes.append(mode);
    }
    root.insert(QStringLiteral("modes"), modes);

    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Compact);
    if (bytes == m_contrastFeedbackCache) {
        return;
    }
    QSaveFile file(contrastFeedbackFilePath());
    if (!file.open(QIODevice::WriteOnly)) {
        return;
    }
    file.write(bytes);
    if (file.commit()) {
        m_contrastFeedbackCache = bytes;
    }
}

RectF NekoLiquidGlassEffect::glassRect(EffectWindow *w) const
{
    const qreal top = std::min<qreal>(m_shapeInsetTop, w->height() - 1);
    const qreal height = std::max<qreal>(1, w->height() - top - m_shapeInsetBottom);
    return RectF(0, top, w->width(), height);
}

bool NekoLiquidGlassEffect::matches(EffectWindow *w) const
{
    if (w->isDeleted() || w->isDesktop()) {
        return false;
    }
    if (!m_matchCaption.isEmpty() && w->caption() == m_matchCaption) {
        return true;
    }
    if (!m_matchClass.isEmpty() && w->windowClass().contains(m_matchClass, Qt::CaseInsensitive)) {
        return true;
    }
    // Layer-shell docks have no title, so match them by window class, but only Dock-type windows.
    if (!m_matchDockClass.isEmpty() && w->isDock() && w->windowClass().contains(m_matchDockClass, Qt::CaseInsensitive)) {
        return true;
    }
    return false;
}

void NekoLiquidGlassEffect::updateWindow(EffectWindow *w)
{
    if (matches(w)) {
        WindowData &data = m_windows[w];
        if (!data.item) {
            data.item = std::make_unique<BackgroundEffectItem>(w->windowItem());
            qCInfo(NEKOLIQUIDGLASS) << "Applying liquid glass to" << w->caption() << w->windowClass();
        }
        // All refraction samples stay inside the window, so the effect area is the window itself.
        data.item->setEffectBoundingRect(glassRect(w));
        w->addRepaintFull();
    } else if (auto it = m_windows.find(w); it != m_windows.end()) {
        if (it->second.hiddenByUs && w->window()) {
            w->window()->setHidden(false);
        }
        effects->makeOpenGLContextCurrent();
        m_windows.erase(it);
        w->addRepaintFull();
    }
}

void NekoLiquidGlassEffect::slotWindowAdded(EffectWindow *w)
{
    connect(w, &EffectWindow::windowFrameGeometryChanged, this, [this](EffectWindow *window) {
        updateWindow(window);
        scheduleDodgeCheck();
    });
    connect(w, &EffectWindow::minimizedChanged, this, &NekoLiquidGlassEffect::scheduleDodgeCheck);
    connect(w, &EffectWindow::windowHiddenChanged, this, &NekoLiquidGlassEffect::scheduleDodgeCheck);
    connect(w, &EffectWindow::windowDesktopsChanged, this, &NekoLiquidGlassEffect::scheduleDodgeCheck);
    if (Window *window = w->window()) {
        connect(window, &Window::captionChanged, this, [this, w]() {
            updateWindow(w);
        });
    }
    if (w->isDock()) {
        qCDebug(NEKOLIQUIDGLASS) << "dock window added: caption" << w->caption() << "class" << w->windowClass();
    }
    updateWindow(w);
    scheduleDodgeCheck();
}

void NekoLiquidGlassEffect::slotWindowDeleted(EffectWindow *w)
{
    if (auto it = m_windows.find(w); it != m_windows.end()) {
        effects->makeOpenGLContextCurrent();
        m_windows.erase(it);
    }
    scheduleDodgeCheck();
}

void NekoLiquidGlassEffect::slotViewRemoved(RenderView *view)
{
    effects->makeOpenGLContextCurrent();
    for (auto &[window, data] : m_windows) {
        data.render.erase(view);
    }
}

// ---- Dodge windows -------------------------------------------------------------------------
//
// When any ordinary window overlaps a glass window (the dock), the dock slides down and fades
// out. Once fully out it is really hidden (Window::setHidden) so clicks reach the window above.
// When nothing overlaps any more it is unhidden and animates back in.

static qreal easeInOutCubic(qreal t)
{
    return t < 0.5 ? 4 * t * t * t : 1 - std::pow(-2 * t + 2, 3) / 2;
}

void NekoLiquidGlassEffect::scheduleDodgeCheck()
{
    // Coalesce bursts of signals (a drag emits one per step) and stay out of the paint path.
    if (m_dodgeCheckPending) {
        return;
    }
    m_dodgeCheckPending = true;
    QTimer::singleShot(0, this, [this]() {
        m_dodgeCheckPending = false;
        updateDodge();
    });
}

bool NekoLiquidGlassEffect::overlapsDock(EffectWindow *dock) const
{
    const RectF dockRect = glassRect(dock).translated(dock->frameGeometry().topLeft());
    const auto windows = effects->stackingOrder();
    for (EffectWindow *w : windows) {
        if (w == dock || m_windows.contains(w) || w->isDeleted() || w->isMinimized() || !w->isOnCurrentDesktop()) {
            continue;
        }
        if (!(w->isNormalWindow() || w->isDialog() || w->isUtility())) {
            continue;
        }
        if (w->window() && w->window()->isHidden()) {
            continue;
        }
        if (m_dodgeIgnore.contains(w->caption())) {
            continue;
        }
        if (w->frameGeometry().intersects(dockRect)) {
            qCDebug(NEKOLIQUIDGLASS) << "dock" << dockRect << "overlapped by" << w->caption() << w->frameGeometry();
            return true;
        }
    }
    return false;
}

void NekoLiquidGlassEffect::updateDodge()
{
    for (auto &[dock, data] : m_windows) {
        const bool want = m_dodgeWindows && dock->isDock() && overlapsDock(dock);
        if (want == data.wantHidden) {
            continue;
        }
        data.wantHidden = want;
        qCDebug(NEKOLIQUIDGLASS) << (want ? "hiding" : "showing") << dock->caption() << dock->frameGeometry();
        data.lastTick = std::chrono::steady_clock::now();
        if (!want && data.hiddenByUs) {
            // Bring it back (still drawn fully faded/slid out) and let the animation run.
            setDockHidden(dock, data, false);
        }
        dock->addRepaintFull();
        effects->addRepaintFull();
    }
}

void NekoLiquidGlassEffect::setDockHidden(EffectWindow *dock, WindowData &data, bool hidden)
{
    if (Window *window = dock->window()) {
        window->setHidden(hidden);
        data.hiddenByUs = hidden;
    }
}

bool NekoLiquidGlassEffect::isAnimating(const WindowData &data) const
{
    return data.wantHidden ? data.hideProgress < 1.0 : data.hideProgress > 0.0;
}

void NekoLiquidGlassEffect::prePaintScreen(ScreenPrePaintData &data)
{
    m_currentView = data.view;

    const auto now = std::chrono::steady_clock::now();
    for (auto &[w, info] : m_windows) {
        if (!isAnimating(info)) {
            continue;
        }
        const qreal step = std::chrono::duration<qreal>(now - info.lastTick) / std::chrono::duration<qreal>(m_hideDuration);
        info.lastTick = now;
        info.hideProgress = std::clamp(info.hideProgress + (info.wantHidden ? step : -step), 0.0, 1.0);
        if (info.wantHidden && info.hideProgress >= 1.0 && !info.hiddenByUs) {
            // Fully out: hide for real, but not from inside the paint pass.
            QTimer::singleShot(0, this, [this, win = QPointer<EffectWindow>(w)]() {
                if (!win) {
                    return;
                }
                if (auto it = m_windows.find(win); it != m_windows.end() && it->second.wantHidden && it->second.hideProgress >= 1.0) {
                    setDockHidden(win, it->second, true);
                }
            });
        }
    }

    effects->prePaintScreen(data);
}

void NekoLiquidGlassEffect::postPaintScreen()
{
    for (auto &[w, info] : m_windows) {
        if (isAnimating(info)) {
            effects->addRepaintFull();
            break;
        }
    }
    effects->postPaintScreen();
}

void NekoLiquidGlassEffect::prePaintWindow(RenderView *view, EffectWindow *w, WindowPrePaintData &data)
{
    if (auto it = m_windows.find(w); it != m_windows.end() && it->second.hideProgress > 0.0) {
        data.setTransformed();
    }
    effects->prePaintWindow(view, w, data);
}

bool NekoLiquidGlassEffect::paintWindow(const RenderTarget &renderTarget, const RenderViewport &viewport, EffectWindow *w, int mask, const Region &deviceRegion, WindowPaintData &data)
{
    if (auto it = m_windows.find(w); it != m_windows.end() && it->second.hideProgress > 0.0) {
        const qreal e = easeInOutCubic(it->second.hideProgress);
        // Slide to just past the bottom of the screen the dock is on.
        qreal distance = w->height() * 1.5;
        if (LogicalOutput *output = w->screen()) {
            distance = std::max<qreal>(distance * 0.5, output->geometry().bottom() - w->frameGeometry().top() + 8);
        }
        data.translate(0, e * distance);
        data.multiplyOpacity(1.0 - e);
    }
    return effects->paintWindow(renderTarget, viewport, w, mask, deviceRegion, data);
}

bool NekoLiquidGlassEffect::isActive() const
{
    return m_shader && !m_windows.empty() && !effects->isScreenLocked();
}

bool NekoLiquidGlassEffect::drawWindow(const RenderTarget &renderTarget, const RenderViewport &viewport, EffectWindow *w, int mask, const Region &deviceRegion, WindowPaintData &data)
{
    if (auto it = m_windows.find(w); it != m_windows.end()) {
        paintGlass(renderTarget, viewport, w, it->second, mask, deviceRegion, data);
    }
    return effects->drawWindow(renderTarget, viewport, w, mask, deviceRegion, data);
}

void NekoLiquidGlassEffect::paintGlass(const RenderTarget &renderTarget, const RenderViewport &viewport, EffectWindow *w, WindowData &info, int mask, const Region &deviceRegion, const WindowPaintData &data)
{
    Q_UNUSED(mask)
    // Translation (our hide slide) is supported; scaling (e.g. open/close animations) is not yet.
    if (!qFuzzyCompare(data.xScale(), 1.0) || !qFuzzyCompare(data.yScale(), 1.0)) {
        return;
    }
    if (data.opacity() * w->opacity() <= 0.0) {
        return;
    }

    const qreal scale = viewport.scale();
    const Rect backgroundRect = RectF(w->pos().x() + data.xTranslation(), w->pos().y() + data.yTranslation(), w->width(), w->height()).rounded();
    const Rect deviceBackgroundRect = viewport.mapToDeviceCoordinates(backgroundRect).rounded();
    const Rect scaledBackgroundRect = backgroundRect.scaled(scale).rounded();
    if (backgroundRect.isEmpty()) {
        return;
    }

    // Parts of the glass that actually need painting this frame, in device pixels relative to the window.
    QList<RectF> effectiveShape;
    const RectF localDeviceRect(0, 0, scaledBackgroundRect.width(), scaledBackgroundRect.height());
    if (deviceRegion != Region::infinite()) {
        for (const Rect &clip : deviceRegion.rects()) {
            const RectF r = RectF(clip.translated(-deviceBackgroundRect.topLeft())).intersected(localDeviceRect);
            if (!r.isEmpty()) {
                effectiveShape.append(r);
            }
        }
    } else {
        effectiveShape.append(localDeviceRect);
    }
    if (effectiveShape.isEmpty()) {
        return;
    }

    // (Re)allocate the backdrop texture at device resolution.
    RenderData &render = info.render[m_currentView];
    GLenum textureFormat = GL_RGBA8;
    if (renderTarget.texture()) {
        textureFormat = renderTarget.texture()->internalFormat();
    }
    const QSize textureSize = scaledBackgroundRect.size();
    if (!render.texture || render.texture->size() != textureSize || render.texture->internalFormat() != textureFormat) {
        render.framebuffer.reset();
        render.texture = GLTexture::allocate(textureFormat, textureSize);
        if (!render.texture) {
            qCWarning(NEKOLIQUIDGLASS) << "Failed to allocate backdrop texture";
            return;
        }
        render.texture->setFilter(GL_LINEAR);
        render.texture->setWrapMode(GL_CLAMP_TO_EDGE);
        render.framebuffer = std::make_unique<GLFramebuffer>(render.texture.get());
        if (!render.framebuffer->valid()) {
            qCWarning(NEKOLIQUIDGLASS) << "Failed to create backdrop framebuffer";
            render.framebuffer.reset();
            render.texture.reset();
            return;
        }
        EglContext::currentContext()->pushFramebuffer(render.framebuffer.get());
        glClearColor(0, 0, 0, 0);
        glClear(GL_COLOR_BUFFER_BIT);
        EglContext::currentContext()->popFramebuffer();
    }

    // Copy the freshly painted backdrop. Unchanged areas keep last frame's copy; the
    // BackgroundEffectItem guarantees the whole window is repainted when anything below changes.
    const Region dirtyRegion = viewport.mapFromDeviceCoordinatesContained(deviceRegion) & backgroundRect;
    for (const Rect &dirty : dirtyRegion.rects()) {
        const Rect dest = RectF(dirty.translated(-backgroundRect.topLeft())).scaled(scale).rounded();
        render.framebuffer->blitFromRenderTarget(renderTarget, viewport, dirty, dest);
    }

    // Geometry: the clipped rects, in device pixels relative to the window, with matching texcoords.
    GLVertexBuffer *vbo = GLVertexBuffer::streamingBuffer();
    vbo->reset();
    vbo->setAttribLayout(std::span(GLVertexBuffer::GLVertex2DLayout), sizeof(GLVertex2D));
    const int vertexCount = effectiveShape.size() * 6;
    if (auto result = vbo->map<GLVertex2D>(vertexCount)) {
        auto map = *result;
        size_t i = 0;
        const float tw = textureSize.width();
        const float th = textureSize.height();
        for (const RectF &rect : effectiveShape) {
            const float x0 = rect.left(), y0 = rect.top(), x1 = rect.right(), y1 = rect.bottom();
            const float u0 = x0 / tw, v0 = 1.0f - y0 / th, u1 = x1 / tw, v1 = 1.0f - y1 / th;
            map[i++] = GLVertex2D{.position = QVector2D(x0, y0), .texcoord = QVector2D(u0, v0)};
            map[i++] = GLVertex2D{.position = QVector2D(x1, y1), .texcoord = QVector2D(u1, v1)};
            map[i++] = GLVertex2D{.position = QVector2D(x0, y1), .texcoord = QVector2D(u0, v1)};
            map[i++] = GLVertex2D{.position = QVector2D(x0, y0), .texcoord = QVector2D(u0, v0)};
            map[i++] = GLVertex2D{.position = QVector2D(x1, y0), .texcoord = QVector2D(u1, v0)};
            map[i++] = GLVertex2D{.position = QVector2D(x1, y1), .texcoord = QVector2D(u1, v1)};
        }
        vbo->unmap();
    } else {
        qCWarning(NEKOLIQUIDGLASS) << "Failed to map vertex buffer";
        return;
    }

    ShaderManager::instance()->pushShader(m_shader.get());

    QMatrix4x4 projection = viewport.projectionMatrix();
    projection.translate(scaledBackgroundRect.x(), scaledBackgroundRect.y());

    // The glass shape is the window minus the top/bottom insets.
    const RectF shape = glassRect(w);
    const float halfW = textureSize.width() * 0.5f;
    const float halfH = shape.height() * scale * 0.5f;
    const float centerY = shape.y() * scale + halfH;
    const float radius = m_cornerRadius > 0 ? std::min<float>(m_cornerRadius * scale, std::min(halfW, halfH))
                                            : std::min(halfW, halfH);

    m_shader->setUniform(m_loc.mvp, projection);
    m_shader->setUniform(m_loc.box, QVector4D(halfW, centerY, halfW, halfH));
    m_shader->setUniform(m_loc.texSize, QVector2D(textureSize.width(), textureSize.height()));
    m_shader->setUniform(m_loc.radius, radius);
    m_shader->setUniform(m_loc.squircle, float(m_squircle));
    m_shader->setUniform(m_loc.bezel, float(m_bezelWidth * scale));
    m_shader->setUniform(m_loc.refraction, float(m_refraction * scale));
    m_shader->setUniform(m_loc.aberration, float(m_aberration));
    m_shader->setUniform(m_loc.blurRadius, float(m_blurRadius * scale));
    m_shader->setUniform(m_loc.saturation, float(m_saturation));
    m_shader->setUniform(m_loc.tint, QVector4D(m_tint.redF(), m_tint.greenF(), m_tint.blueF(), m_tint.alphaF()));
    m_shader->setUniform(m_loc.highlight, float(m_highlight));
    m_shader->setUniform(m_loc.opacity, float(w->opacity() * data.opacity()));

    render.texture->bind();

    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    vbo->bindArrays();
    vbo->draw(GL_TRIANGLES, 0, vertexCount);
    vbo->unbindArrays();

    // Draw every key as its own piece of glass. The key rectangles come from the
    // QML layout through neko-osk-keys.json; the panel itself remains one
    // window-sized glass shape behind them.
    if (m_keyGlassEnabled && keyGeometryMatches(w)) {
        struct KeyRange
        {
            int first = 0;
            int count = 0;
        };
        QVector<QRectF> keyQuads;
        QVector<KeyRange> ranges;
        ranges.reserve(m_keyRects.size());

        for (int index = 0; index < m_keyRects.size(); ++index) {
            const QRectF logical = m_keyRects.at(index);
            const QRectF device(logical.x() * scale, logical.y() * scale,
                                logical.width() * scale, logical.height() * scale);
            const int first = keyQuads.size();
            for (const RectF &clip : effectiveShape) {
                const QRectF clipped = device.intersected(
                    QRectF(clip.x(), clip.y(), clip.width(), clip.height()));
                if (!clipped.isEmpty()) {
                    keyQuads.append(clipped);
                }
            }
            ranges.append({first * 6, static_cast<int>((keyQuads.size() - first) * 6)});
        }

        if (!keyQuads.isEmpty()) {
            vbo->reset();
            vbo->setAttribLayout(std::span(GLVertexBuffer::GLVertex2DLayout), sizeof(GLVertex2D));
            bool mapped = false;
            if (auto result = vbo->map<GLVertex2D>(keyQuads.size() * 6)) {
                auto map = *result;
                size_t i = 0;
                const float tw = textureSize.width();
                const float th = textureSize.height();
                for (const QRectF &rect : keyQuads) {
                    const float x0 = rect.left();
                    const float y0 = rect.top();
                    const float x1 = rect.right();
                    const float y1 = rect.bottom();
                    const float u0 = x0 / tw, v0 = 1.0f - y0 / th;
                    const float u1 = x1 / tw, v1 = 1.0f - y1 / th;
                    map[i++] = GLVertex2D{.position = QVector2D(x0, y0), .texcoord = QVector2D(u0, v0)};
                    map[i++] = GLVertex2D{.position = QVector2D(x1, y1), .texcoord = QVector2D(u1, v1)};
                    map[i++] = GLVertex2D{.position = QVector2D(x0, y1), .texcoord = QVector2D(u0, v1)};
                    map[i++] = GLVertex2D{.position = QVector2D(x0, y0), .texcoord = QVector2D(u0, v0)};
                    map[i++] = GLVertex2D{.position = QVector2D(x1, y0), .texcoord = QVector2D(u1, v0)};
                    map[i++] = GLVertex2D{.position = QVector2D(x1, y1), .texcoord = QVector2D(u1, v1)};
                }
                vbo->unmap();
                mapped = true;
            } else {
                qCWarning(NEKOLIQUIDGLASS) << "Failed to map key vertex buffer";
            }

            if (mapped) {
                vbo->bindArrays();
                for (int index = 0; index < m_keyRects.size(); ++index) {
                    const KeyRange range = ranges.at(index);
                    if (range.count <= 0) {
                        continue;
                    }
                    const QRectF logical = m_keyRects.at(index);
                    const float halfW = logical.width() * scale * 0.5f;
                    const float halfH = logical.height() * scale * 0.5f;
                    const float centerX = logical.x() * scale + halfW;
                    const float centerY = logical.y() * scale + halfH;
                    const float keyRadius = std::clamp<float>(
                        m_keyRadii.at(index) * scale, 0.0f, std::min(halfW, halfH));
                    m_shader->setUniform(m_loc.box, QVector4D(centerX, centerY, halfW, halfH));
                    m_shader->setUniform(m_loc.radius, keyRadius);
                    m_shader->setUniform(m_loc.bezel, float(m_keyBezelWidth * scale));
                    m_shader->setUniform(m_loc.refraction, float(m_keyRefraction * scale));
                    vbo->draw(GL_TRIANGLES, range.first, range.count);
                }
                vbo->unbindArrays();
            }
        }

    }

    glDisable(GL_BLEND);

    ShaderManager::instance()->popShader();

    if (keyGeometryMatches(w) && !m_contrastRects.isEmpty()
        && !m_keyGeometryGeneration.isEmpty()) {
        const auto now = std::chrono::steady_clock::now();
        if (now - m_lastContrastSample >= std::chrono::milliseconds(350)) {
            m_lastContrastSample = now;
            sampleContrast(render.texture.get(), scale);
        }
    }
}

} // namespace KWin
