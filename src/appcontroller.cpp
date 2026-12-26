// SPDX-License-Identifier: MIT
#include "appcontroller.h"

#include "backgroundblur.h"
#include "panelgeometry.h"
#include "protocols/relative-pointer-client-protocol.h"

#include <QAction>
#include <QActionGroup>
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QMenu>
#include <QPalette>
#include <QSaveFile>
#include <QScreen>
#include <QSettings>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QSystemTrayIcon>
#include <QTextStream>
#include <QVector>
#include <QWindow>
#include <QtMath>
#include <QQuickItem>
#include <QUuid>

#include <cstring>

#include <qguiapplication_platform.h>
#include <qpa/qplatformwindow_p.h>
#include <wayland-client.h>

namespace
{
struct GlassOpacityLevel
{
    QString label;
    qreal scale;
};

const QVector<GlassOpacityLevel> &glassOpacityLevels()
{
    static const QVector<GlassOpacityLevel> levels = {
        {QStringLiteral("极透明"), 0.45},
        {QStringLiteral("更透明"), 0.70},
        {QStringLiteral("默认"), 1.00},
        {QStringLiteral("更不透明"), 1.35},
        {QStringLiteral("最不透明"), 1.60},
    };
    return levels;
}

constexpr int kDefaultGlassOpacityLevel = 2;

QIcon appIcon()
{
    QIcon icon(QStringLiteral(":/assets/neko-osk-128.png"));
    if (icon.isNull()) {
        icon = QIcon::fromTheme(QStringLiteral("input-keyboard"));
    }
    return icon;
}

QSize screenSizeForWindow(const QWindow *window)
{
    QScreen *screen = window ? window->screen() : nullptr;
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }
    return screen ? screen->geometry().size() : QSize();
}

void clampWindowPosition(int &x, int &y, const QSize &screenSize, const QSize &windowSize,
                         int bottomInset)
{
    const int maxX = qMax(0, screenSize.width() - windowSize.width());
    const int maxY = qMax(0, screenSize.height() - bottomInset - windowSize.height());
    x = qBound(0, x, maxX);
    y = qBound(0, y, maxY);
}

QString runtimeDirectory()
{
    QString runtimeDir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (runtimeDir.isEmpty()) {
        runtimeDir = QDir::tempPath();
    }
    return runtimeDir;
}

QString keyGeometryFilePath()
{
    return runtimeDirectory() + QStringLiteral("/neko-osk-keys.json");
}

QString contrastFeedbackFilePath()
{
    return runtimeDirectory() + QStringLiteral("/neko-osk-contrast.json");
}

bool isEffectivelyVisible(const QQuickItem *item, const QQuickItem *windowContent)
{
    for (const QQuickItem *parent = item; parent && parent != windowContent;
         parent = parent->parentItem()) {
        if (!parent->isVisible()) {
            return false;
        }
    }
    return true;
}

void collectKeyItems(QQuickItem *item, QVector<QQuickItem *> &keys)
{
    if (!item) {
        return;
    }
    if (item->objectName() == QLatin1String("oskKey")) {
        keys.append(item);
    }
    const auto children = item->childItems();
    for (QQuickItem *child : children) {
        collectKeyItems(child, keys);
    }
}

void collectAdaptiveItems(QQuickItem *item, QVector<QQuickItem *> &items)
{
    if (!item) {
        return;
    }
    const QString name = item->objectName();
    if (name == QLatin1String("oskAdaptiveText")
        || name == QLatin1String("oskAdaptiveButton")) {
        items.append(item);
    }
    const auto children = item->childItems();
    for (QQuickItem *child : children) {
        collectAdaptiveItems(child, items);
    }
}
} // namespace

AppController::AppController(QObject *parent)
    : QObject(parent)
{
    const QString theme = qEnvironmentVariable("NEKO_OSK_THEME").trimmed().toLower();
    if (theme == QLatin1String("dark")) {
        m_darkMode = true;
        m_themeForcedByEnvironment = true;
    } else if (theme == QLatin1String("light")) {
        m_darkMode = false;
        m_themeForcedByEnvironment = true;
    } else {
        QSettings settings;
        const QString savedTheme = settings.value(QStringLiteral("theme")).toString();
        if (savedTheme == QLatin1String("dark")) {
            m_darkMode = true;
        } else if (savedTheme == QLatin1String("light")) {
            m_darkMode = false;
        } else {
            const QPalette palette = QGuiApplication::palette();
            m_darkMode = palette.color(QPalette::Window).lightness() < 128;
        }
    }

    const QString motion = qEnvironmentVariable("NEKO_OSK_AMBIENT_MOTION").trimmed().toLower();
    m_ambientMotion = (motion == QLatin1String("1") || motion == QLatin1String("true")
                       || motion == QLatin1String("yes") || motion == QLatin1String("on"));

    {
        QSettings settings;
        m_manualPosition = settings.value(QStringLiteral("positionMode")).toString()
                           == QLatin1String("manual");
        if (m_manualPosition) {
            m_windowX = settings.value(QStringLiteral("positionX"), 0).toInt();
            m_windowY = settings.value(QStringLiteral("positionY"), 0).toInt();
        }
        m_halfSize = settings.value(QStringLiteral("halfSize"), false).toBool();
        m_fullKeys = settings.value(QStringLiteral("fullKeys"), false).toBool();
        m_glassOpacityLevel = qBound(
            0, settings.value(QStringLiteral("glassOpacityLevel"),
                              kDefaultGlassOpacityLevel).toInt(),
            int(glassOpacityLevels().size()) - 1);
    }

    connect(&m_ime, &ImeBridge::stateChanged, this, &AppController::imeStateChanged);
    connect(&m_physicalKeyboard, &PhysicalKeyboardState::stateChanged,
            this, &AppController::keyboardStateChanged);

    m_panelTimer.setInterval(2000);
    connect(&m_panelTimer, &QTimer::timeout, this, &AppController::updatePanelInset);

    const QString refraction = qEnvironmentVariable("NEKO_OSK_PHYSICAL_REFRACTION")
                                   .trimmed().toLower();
    if (refraction == QLatin1String("1") || refraction == QLatin1String("true")
        || refraction == QLatin1String("yes") || refraction == QLatin1String("on")) {
        m_physicalRefractionForced = true;
        m_physicalRefraction = true;
    } else if (refraction == QLatin1String("0") || refraction == QLatin1String("false")
               || refraction == QLatin1String("no") || refraction == QLatin1String("off")) {
        m_physicalRefractionForced = true;
        m_physicalRefraction = false;
    } else {
        updateKwinPhysicalRefraction();
        m_glassRefractionTimer.setInterval(2000);
        connect(&m_glassRefractionTimer, &QTimer::timeout,
                this, &AppController::updateKwinPhysicalRefraction);
        m_glassRefractionTimer.start();
    }

    m_contrastPollTimer.setInterval(250);
    connect(&m_contrastPollTimer, &QTimer::timeout, this, &AppController::applyContrastModes);
    m_contrastPollTimer.start();

    createTray();
}

AppController::~AppController()
{
    if (m_relativePointer) {
        zwp_relative_pointer_v1_destroy(m_relativePointer);
        m_relativePointer = nullptr;
    }
    if (m_relativePointerManager) {
        zwp_relative_pointer_manager_v1_destroy(m_relativePointerManager);
        m_relativePointerManager = nullptr;
    }
    if (m_relativeRegistry) {
        wl_registry_destroy(m_relativeRegistry);
        m_relativeRegistry = nullptr;
    }

    if (m_blur) {
        m_blur->detachSurface();
    }
    if (m_tray) {
        m_tray->hide();
        m_tray->setContextMenu(nullptr);
    }
    delete m_trayMenu;
    m_trayMenu = nullptr;
}

void AppController::createTray()
{
    if (m_trayAvailable || !QSystemTrayIcon::isSystemTrayAvailable()) {
        return;
    }

    m_trayMenu = new QMenu;

    m_toggleAction = m_trayMenu->addAction(QStringLiteral("隐藏键盘"));
    connect(m_toggleAction, &QAction::triggered, this, &AppController::toggleWindowVisibility);

    m_pinAction = m_trayMenu->addAction(QStringLiteral("固定到任务栏"));
    m_pinAction->setCheckable(true);
    connect(m_pinAction, &QAction::toggled, this, [this](bool enabled) {
        setPinned(enabled);
    });

    QAction *redockAction = m_trayMenu->addAction(QStringLiteral("重新停靠到任务栏上方"));
    connect(redockAction, &QAction::triggered, this, &AppController::redockWindow);

    m_trayMenu->addSeparator();
    QMenu *glassOpacityMenu = m_trayMenu->addMenu(QStringLiteral("玻璃透明度"));
    m_glassOpacityGroup = new QActionGroup(glassOpacityMenu);
    m_glassOpacityGroup->setExclusive(true);
    const QVector<GlassOpacityLevel> &opacityLevels = glassOpacityLevels();
    for (int i = 0; i < int(opacityLevels.size()); ++i) {
        QAction *action = glassOpacityMenu->addAction(opacityLevels.at(i).label);
        action->setCheckable(true);
        action->setData(i);
        m_glassOpacityGroup->addAction(action);
        connect(action, &QAction::triggered, this, [this, i]() {
            setGlassOpacityLevel(i);
        });
    }

    m_trayMenu->addSeparator();
    QAction *quitAction = m_trayMenu->addAction(QStringLiteral("退出 Neko OSK"));
    connect(quitAction, &QAction::triggered, this, &AppController::quitApp);

    m_tray = new QSystemTrayIcon(appIcon(), this);
    m_tray->setToolTip(QStringLiteral("Neko 软键盘"));
    m_tray->setContextMenu(m_trayMenu);

    connect(m_tray, &QSystemTrayIcon::activated, this,
            [this](QSystemTrayIcon::ActivationReason reason) {
                if (reason == QSystemTrayIcon::Trigger
                    || reason == QSystemTrayIcon::DoubleClick) {
                    toggleWindowVisibility();
                }
            });
    connect(m_trayMenu, &QMenu::aboutToShow, this, &AppController::updateTrayState);

    m_trayAvailable = true;
    m_tray->show();
    updateTrayState();
}

void AppController::updateTrayState()
{
    if (!m_tray) {
        return;
    }
    const bool visible = m_window && m_window->isVisible();
    if (m_toggleAction) {
        m_toggleAction->setText(visible ? QStringLiteral("隐藏键盘")
                                       : QStringLiteral("显示键盘"));
    }
    if (m_pinAction) {
        const QSignalBlocker blocker(m_pinAction);
        m_pinAction->setChecked(pinned());
    }
    if (m_glassOpacityGroup) {
        const QList<QAction *> actions = m_glassOpacityGroup->actions();
        for (QAction *action : actions) {
            action->setChecked(action->data().toInt() == m_glassOpacityLevel);
        }
    }
    m_tray->setToolTip(visible ? QStringLiteral("Neko 软键盘 · 点击隐藏")
                               : QStringLiteral("Neko 软键盘 · 点击显示"));
}

QString AppController::autostartFilePath() const
{
    const QString configDir = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
    return configDir + QStringLiteral("/autostart/neko-osk.desktop");
}

bool AppController::pinned() const
{
    return QFileInfo::exists(autostartFilePath());
}

qreal AppController::glassOpacity() const
{
    return glassOpacityLevels().at(m_glassOpacityLevel).scale;
}

void AppController::updateKwinPhysicalRefraction()
{
    if (m_physicalRefractionForced) {
        return;
    }

    QDBusMessage request = QDBusMessage::createMethodCall(
        QStringLiteral("org.kde.KWin"), QStringLiteral("/Effects"),
        QStringLiteral("org.kde.kwin.Effects"), QStringLiteral("isEffectLoaded"));
    request << QStringLiteral("neko-liquidglass");
    const QDBusMessage reply = QDBusConnection::sessionBus().call(
        request, QDBus::Block, 200);

    bool loaded = false;
    if (reply.type() == QDBusMessage::ReplyMessage && !reply.arguments().isEmpty()) {
        loaded = reply.arguments().constFirst().toBool();
    }
    if (loaded == m_physicalRefraction) {
        return;
    }
    m_physicalRefraction = loaded;
    emit physicalRefractionChanged();
}

bool AppController::writeAutostart(bool enabled)
{
    const QString path = autostartFilePath();
    if (!enabled) {
        return !QFileInfo::exists(path) || QFile::remove(path);
    }

    if (!QDir().mkpath(QFileInfo(path).absolutePath())) {
        return false;
    }

    QString executable = QCoreApplication::applicationFilePath();
    executable.replace(QLatin1Char('%'), QStringLiteral("%%"));
    executable.replace(QLatin1Char('"'), QStringLiteral("\\\""));

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }

    QTextStream out(&file);
    out << "[Desktop Entry]\n";
    out << "Type=Application\n";
    out << "Name=Neko OSK\n";
    out << "Comment=Neko OSK - Apple Liquid Glass style on-screen keyboard\n";
    out << "Exec=\"" << executable << "\"\n";
    out << "Icon=neko-osk\n";
    out << "Terminal=false\n";
    out << "StartupNotify=false\n";
    out << "OnlyShowIn=KDE;\n";
    out << "X-KDE-autostart-after=panel;\n";
    out << "X-GNOME-Autostart-enabled=true\n";
    return file.commit();
}

void AppController::setPinned(bool enabled)
{
    const bool wasPinned = pinned();
    if (!writeAutostart(enabled)) {
        qWarning() << "Neko OSK: cannot update autostart entry" << autostartFilePath();
        updateTrayState();
        return;
    }
    if (wasPinned != pinned()) {
        emit pinnedChanged();
    }
    updateTrayState();
}

void AppController::attachWindow(QQuickWindow *window)
{
    if (!window || m_window == window) {
        return;
    }
    m_window = window;

    window->setIcon(appIcon());
    window->setTitle(QStringLiteral("Neko OSK"));
    window->setFlags(window->flags() | Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus);

    m_bottomInset = PanelGeometry::bottomInset();

    auto *layer = LayerShellQt::Window::get(window);
    m_layer = layer;
    layer->setLayer(LayerShellQt::Window::LayerTop);
    layer->setAnchors({LayerShellQt::Window::AnchorTop, LayerShellQt::Window::AnchorLeft});
    layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
    layer->setExclusiveZone(-1);
    layer->setScope(QStringLiteral("neko-osk"));
    layer->setActivateOnShow(false);
    layer->setWantsToBeOnActiveScreen(false);

    m_positionApplied = false;
    refreshWindowPosition();

    m_blur = std::make_unique<BackgroundBlur>(window, 30);
    m_blur->initialize();

    connect(window, &QWindow::visibleChanged, this, [this](bool) {
        updateTrayState();
    });
    connect(window, &QWindow::widthChanged, this, [this](int) {
        refreshWindowPosition();
    });
    connect(window, &QWindow::heightChanged, this, [this](int) {
        refreshWindowPosition();
    });
    connect(window, &QWindow::screenChanged, this, [this](QScreen *) {
        refreshWindowPosition();
    });

    window->show();
    QTimer::singleShot(0, this, [this]() {
        refreshWindowPosition();
    });
    connect(window, &QWindow::widthChanged, this, [this](int) {
        QTimer::singleShot(50, this, &AppController::exportKeyGeometry);
        QTimer::singleShot(300, this, &AppController::exportKeyGeometry);
    });
    connect(window, &QWindow::heightChanged, this, [this](int) {
        QTimer::singleShot(50, this, &AppController::exportKeyGeometry);
        QTimer::singleShot(300, this, &AppController::exportKeyGeometry);
    });
    QTimer::singleShot(100, this, &AppController::exportKeyGeometry);
    QTimer::singleShot(500, this, &AppController::exportKeyGeometry);
    if (m_blur) {
        m_blur->attachSurface();
        QTimer::singleShot(80, this, [this]() {
            if (m_blur) {
                m_blur->attachSurface();
            }
        });
    }

    m_panelTimer.start();
    setupRelativePointer();
    updateTrayState();
}

void AppController::exportKeyGeometry()
{
    if (!m_window) {
        return;
    }

    QVector<QQuickItem *> items;
    collectKeyItems(m_window->contentItem(), items);

    QJsonArray keys;
    QJsonArray samples;
    QVector<QPointer<QQuickItem>> sampleItems;
    for (QQuickItem *item : items) {
        if (!isEffectivelyVisible(item, m_window->contentItem())) {
            continue;
        }
        const qreal w = item->width();
        const qreal h = item->height();
        if (w <= 0 || h <= 0) {
            continue;
        }
        const QPointF pos = item->mapToItem(m_window->contentItem(), QPointF(0, 0));
        QJsonObject key;
        key.insert(QStringLiteral("x"), pos.x());
        key.insert(QStringLiteral("y"), pos.y());
        key.insert(QStringLiteral("w"), w);
        key.insert(QStringLiteral("h"), h);
        key.insert(QStringLiteral("r"), item->property("keyRadius").toDouble());
        keys.append(key);

        QJsonObject sample;
        sample.insert(QStringLiteral("x"), pos.x() + w * 0.12);
        sample.insert(QStringLiteral("y"), pos.y() + h * 0.15);
        sample.insert(QStringLiteral("w"), w * 0.76);
        sample.insert(QStringLiteral("h"), h * 0.65);
        samples.append(sample);
        sampleItems.append(item);
    }

    QVector<QQuickItem *> adaptiveItems;
    collectAdaptiveItems(m_window->contentItem(), adaptiveItems);
    for (QQuickItem *item : adaptiveItems) {
        if (!isEffectivelyVisible(item, m_window->contentItem())) {
            continue;
        }
        const qreal w = item->width();
        const qreal h = item->height();
        if (w <= 0 || h <= 0) {
            continue;
        }
        const QPointF pos = item->mapToItem(m_window->contentItem(), QPointF(0, 0));
        QJsonObject sample;
        sample.insert(QStringLiteral("x"), pos.x());
        sample.insert(QStringLiteral("y"), pos.y());
        sample.insert(QStringLiteral("w"), w);
        sample.insert(QStringLiteral("h"), h);
        samples.append(sample);
        sampleItems.append(item);
    }

    QJsonObject root;
    root.insert(QStringLiteral("width"), m_window->width());
    root.insert(QStringLiteral("height"), m_window->height());
    root.insert(QStringLiteral("keys"), keys);
    root.insert(QStringLiteral("samples"), samples);

    const QByteArray signature = QJsonDocument(root).toJson(QJsonDocument::Compact);
    if (signature == m_keyGeometrySignature) {
        return;
    }
    const QString generation = QUuid::createUuid().toString(QUuid::WithoutBraces);
    root.insert(QStringLiteral("generation"), generation);

    QSaveFile file(keyGeometryFilePath());
    if (!file.open(QIODevice::WriteOnly)) {
        return;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    if (!file.commit()) {
        return;
    }
    m_keyGeometrySignature = signature;
    m_keyGeometryGeneration = generation;
    m_contrastItems = sampleItems;
    m_contrastFeedbackCache.clear();
}

void AppController::applyContrastModes()
{
    if (m_keyGeometryGeneration.isEmpty() || m_contrastItems.isEmpty()) {
        return;
    }

    QFile file(contrastFeedbackFilePath());
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }
    const QByteArray bytes = file.readAll();
    if (bytes == m_contrastFeedbackCache) {
        return;
    }
    m_contrastFeedbackCache = bytes;

    QJsonParseError error{};
    const QJsonDocument document = QJsonDocument::fromJson(bytes, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        return;
    }
    const QJsonObject root = document.object();
    if (root.value(QStringLiteral("generation")).toString() != m_keyGeometryGeneration) {
        return;
    }
    const QJsonArray modes = root.value(QStringLiteral("modes")).toArray();
    if (modes.size() != m_contrastItems.size()) {
        return;
    }
    for (qsizetype i = 0; i < modes.size(); ++i) {
        const int mode = modes.at(i).toInt(-1);
        if (mode != 0 && mode != 1) {
            continue;
        }
        QQuickItem *item = m_contrastItems.at(i);
        if (item) {
            item->setProperty("contrastMode", mode);
        }
    }
}

void AppController::showWindow()
{
    if (!m_window) {
        return;
    }
    if (!m_window->isVisible()) {
        refreshWindowPosition();
        m_window->show();
        if (m_blur) {
            m_blur->attachSurface();
            QTimer::singleShot(80, this, [this]() {
                if (m_blur) {
                    m_blur->attachSurface();
                }
            });
        }
    }
    updateTrayState();
}

void AppController::hideWindow()
{
    if (m_window && m_window->isVisible()) {
        if (m_blur) {
            m_blur->detachSurface();
        }
        m_window->hide();
    }
    updateTrayState();
}

void AppController::toggleWindowVisibility()
{
    if (m_window && m_window->isVisible()) {
        hideWindow();
    } else {
        showWindow();
    }
}

void AppController::updatePanelInset()
{
    if (!m_layer) {
        return;
    }
    const int inset = PanelGeometry::bottomInset();
    if (inset != m_bottomInset) {
        m_bottomInset = inset;
    }
    if (!m_dragging) {
        refreshWindowPosition();
    }
}

void AppController::tapKey(int keyCode, int modifiers)
{
    m_injector.tapKey(keyCode, modifiers);
}

void AppController::toggleIme()
{
    m_ime.toggle();
}

void AppController::hideToTray()
{
    if (m_trayAvailable) {
        hideWindow();
    }
}

void AppController::quitApp()
{
    if (m_blur) {
        m_blur->detachSurface();
    }
    if (m_tray) {
        m_tray->hide();
    }
    QCoreApplication::quit();
}

void AppController::toggleTheme()
{
    m_darkMode = !m_darkMode;
    if (!m_themeForcedByEnvironment) {
        QSettings settings;
        settings.setValue(QStringLiteral("theme"),
                          m_darkMode ? QStringLiteral("dark") : QStringLiteral("light"));
    }
    emit darkModeChanged();
}

void AppController::toggleHalfSize()
{
    m_halfSize = !m_halfSize;
    QSettings settings;
    settings.setValue(QStringLiteral("halfSize"), m_halfSize);
    emit halfSizeChanged();
}

void AppController::toggleFullKeys()
{
    m_fullKeys = !m_fullKeys;
    QSettings settings;
    settings.setValue(QStringLiteral("fullKeys"), m_fullKeys);
    emit fullKeysChanged();
}

void AppController::setGlassOpacityLevel(int level)
{
    if (level < 0 || level >= int(glassOpacityLevels().size())
        || level == m_glassOpacityLevel) {
        return;
    }
    m_glassOpacityLevel = level;
    QSettings settings;
    settings.setValue(QStringLiteral("glassOpacityLevel"), m_glassOpacityLevel);
    emit glassOpacityChanged();
}

void AppController::applyWindowPosition()
{
    if (!m_layer) {
        return;
    }
    m_layer->setMargins(QMargins(m_windowX, m_windowY, 0, 0));
    m_positionApplied = true;
    if (!m_window) {
        return;
    }

    // Layer-shell margins are double-buffered surface state.  A regular
    // QML repaint is not guaranteed for a static scene, so commit the already
    // mapped surface directly.  This applies the new margins immediately
    // without repainting the whole keyboard for every drag step.
    if (m_window->isVisible()) {
        auto *nativeWindow = m_window->nativeInterface<QNativeInterface::Private::QWaylandWindow>();
        wl_surface *surface = nativeWindow ? nativeWindow->surface() : nullptr;
        if (surface) {
            wl_surface_commit(surface);
            if (auto *nativeApp = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
                nativeApp && nativeApp->display()) {
                wl_display_flush(nativeApp->display());
            }
            return;
        }
    }
    m_window->requestUpdate();
}

void AppController::refreshWindowPosition()
{
    if (!m_window || !m_layer || m_dragging) {
        return;
    }
    const int width = m_window->width();
    const int height = m_window->height();
    const QSize screenSize = screenSizeForWindow(m_window);
    if (width <= 0 || height <= 0 || screenSize.isEmpty()) {
        return;
    }

    int x = m_manualPosition ? m_windowX : (screenSize.width() - width) / 2;
    int y = m_manualPosition ? m_windowY
                             : screenSize.height() - m_bottomInset - height;
    clampWindowPosition(x, y, screenSize, QSize(width, height), m_bottomInset);

    if (x == m_windowX && y == m_windowY && m_positionApplied) {
        return;
    }
    m_windowX = x;
    m_windowY = y;
    applyWindowPosition();
}

void AppController::beginDrag()
{
    if (!m_window) {
        return;
    }
    if (!m_relativePointer) {
        setupRelativePointer();
    }
    m_dragging = true;
    m_dragMoved = false;
    m_dragAccumX = 0;
    m_dragAccumY = 0;
}

void AppController::handleRelativeMotion(double dx, double dy)
{
    if (!m_dragging || !m_window) {
        return;
    }

    m_dragAccumX += dx;
    m_dragAccumY += dy;
    if (!m_dragMoved) {
        if (qAbs(m_dragAccumX) < 3.0 && qAbs(m_dragAccumY) < 3.0) {
            return;
        }
        m_dragMoved = true;
        m_manualPosition = true;
    }

    const int stepX = qRound(m_dragAccumX);
    const int stepY = qRound(m_dragAccumY);
    if (stepX == 0 && stepY == 0) {
        return;
    }
    m_dragAccumX -= stepX;
    m_dragAccumY -= stepY;

    const QSize screenSize = screenSizeForWindow(m_window);
    if (screenSize.isEmpty()) {
        return;
    }
    int targetX = m_windowX + stepX;
    int targetY = m_windowY + stepY;
    clampWindowPosition(targetX, targetY, screenSize,
                        QSize(m_window->width(), m_window->height()), m_bottomInset);

    if (targetX == m_windowX && targetY == m_windowY) {
        return;
    }
    m_windowX = targetX;
    m_windowY = targetY;
    applyWindowPosition();
}

void AppController::endDrag()
{
    if (!m_dragging) {
        return;
    }
    m_dragging = false;

    if (m_dragMoved) {
        m_manualPosition = true;
        QSettings settings;
        settings.setValue(QStringLiteral("positionMode"), QStringLiteral("manual"));
        settings.setValue(QStringLiteral("positionX"), m_windowX);
        settings.setValue(QStringLiteral("positionY"), m_windowY);
    }
    m_dragMoved = false;
    m_dragAccumX = 0;
    m_dragAccumY = 0;
    refreshWindowPosition();
}

void AppController::setupRelativePointer()
{
    if (m_relativePointer) {
        return;
    }
    auto *native = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
    if (!native) {
        return;
    }
    m_waylandDisplay = native->display();
    m_qtPointer = native->pointer();
    if (!m_waylandDisplay) {
        return;
    }
    if (!m_qtPointer) {
        if (m_relativePointerRetries++ < 20) {
            QTimer::singleShot(250, this, &AppController::setupRelativePointer);
        }
        return;
    }

    if (!m_relativeRegistry) {
        m_relativeRegistry = wl_display_get_registry(m_waylandDisplay);
        static const wl_registry_listener listener = {
            &AppController::relativeRegistryGlobal,
            &AppController::relativeRegistryGlobalRemove,
        };
        wl_registry_add_listener(m_relativeRegistry, &listener, this);
        wl_display_roundtrip(m_waylandDisplay);
    }
    if (!m_relativePointerManager) {
        return;
    }

    m_relativePointer = zwp_relative_pointer_manager_v1_get_relative_pointer(
        m_relativePointerManager, m_qtPointer);
    static const zwp_relative_pointer_v1_listener relativeListener = {
        &AppController::relativePointerMotion,
    };
    zwp_relative_pointer_v1_add_listener(m_relativePointer, &relativeListener, this);
}

void AppController::relativeRegistryGlobal(void *data, wl_registry *registry,
                                           std::uint32_t name, const char *interface,
                                           std::uint32_t version)
{
    Q_UNUSED(version)
    auto *self = static_cast<AppController *>(data);
    if (std::strcmp(interface, zwp_relative_pointer_manager_v1_interface.name) == 0) {
        self->m_relativePointerManager = static_cast<zwp_relative_pointer_manager_v1 *>(
            wl_registry_bind(registry, name, &zwp_relative_pointer_manager_v1_interface, 1));
    }
}

void AppController::relativeRegistryGlobalRemove(void *, wl_registry *, std::uint32_t)
{
}

void AppController::relativePointerMotion(void *data, zwp_relative_pointer_v1 *,
                                          std::uint32_t, std::uint32_t,
                                          std::int32_t dx, std::int32_t dy,
                                          std::int32_t, std::int32_t)
{
    auto *self = static_cast<AppController *>(data);
    self->handleRelativeMotion(wl_fixed_to_double(dx), wl_fixed_to_double(dy));
}

void AppController::redockWindow()
{
    if (m_dragging) {
        m_dragging = false;
        m_dragMoved = false;
    }
    m_manualPosition = false;
    QSettings settings;
    settings.setValue(QStringLiteral("positionMode"), QStringLiteral("docked"));
    settings.remove(QStringLiteral("positionX"));
    settings.remove(QStringLiteral("positionY"));
    refreshWindowPosition();
}
