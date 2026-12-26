// SPDX-License-Identifier: MIT
#pragma once

#include "imebridge.h"
#include "keyinjector.h"
#include "physicalkeyboard.h"

#include <QObject>
#include <QPointer>
#include <QQuickItem>
#include <QTimer>
#include <QVector>

#include <QByteArray>

#include <cstdint>
#include <memory>

#include <LayerShellQt/Window>
#include <QQuickWindow>

class BackgroundBlur;
class QAction;
class QActionGroup;
class QMenu;
class QSystemTrayIcon;
struct wl_display;
struct wl_pointer;
struct wl_registry;
struct zwp_relative_pointer_manager_v1;
struct zwp_relative_pointer_v1;

class AppController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool keyboardAvailable READ keyboardAvailable CONSTANT)
    Q_PROPERTY(int imeState READ imeState NOTIFY imeStateChanged)
    Q_PROPERTY(bool imeActive READ imeActive NOTIFY imeStateChanged)
    Q_PROPERTY(bool pinned READ pinned NOTIFY pinnedChanged)
    Q_PROPERTY(bool trayAvailable READ trayAvailable CONSTANT)
    Q_PROPERTY(bool darkMode READ darkMode NOTIFY darkModeChanged)
    Q_PROPERTY(bool ambientMotion READ ambientMotion CONSTANT)
    Q_PROPERTY(bool halfSize READ halfSize NOTIFY halfSizeChanged)
    Q_PROPERTY(bool fullKeys READ fullKeys NOTIFY fullKeysChanged)
    Q_PROPERTY(qreal glassOpacity READ glassOpacity NOTIFY glassOpacityChanged)
    Q_PROPERTY(bool physicalRefraction READ physicalRefraction NOTIFY physicalRefractionChanged)
    Q_PROPERTY(bool shiftHeld READ shiftHeld NOTIFY keyboardStateChanged)
    Q_PROPERTY(bool capsLocked READ capsLocked NOTIFY keyboardStateChanged)
    Q_PROPERTY(bool numLocked READ numLocked NOTIFY keyboardStateChanged)
    Q_PROPERTY(bool scrollLocked READ scrollLocked NOTIFY keyboardStateChanged)

public:
    explicit AppController(QObject *parent = nullptr);
    ~AppController() override;

    bool keyboardAvailable() const { return m_injector.available(); }
    int imeState() const { return m_ime.state(); }
    bool imeActive() const { return m_ime.active(); }
    bool pinned() const;
    bool trayAvailable() const { return m_trayAvailable; }
    bool darkMode() const { return m_darkMode; }
    bool ambientMotion() const { return m_ambientMotion; }
    bool halfSize() const { return m_halfSize; }
    bool fullKeys() const { return m_fullKeys; }
    qreal glassOpacity() const;
    bool physicalRefraction() const { return m_physicalRefraction; }
    bool shiftHeld() const { return m_physicalKeyboard.shiftHeld(); }
    bool capsLocked() const { return m_physicalKeyboard.capsLocked(); }
    bool numLocked() const { return m_physicalKeyboard.numLocked(); }
    bool scrollLocked() const { return m_physicalKeyboard.scrollLocked(); }

    Q_INVOKABLE void tapKey(int keyCode, int modifiers);
    Q_INVOKABLE void toggleIme();
    Q_INVOKABLE void setPinned(bool pinned);
    Q_INVOKABLE void hideToTray();
    Q_INVOKABLE void quitApp();
    Q_INVOKABLE void toggleTheme();
    Q_INVOKABLE void toggleHalfSize();
    Q_INVOKABLE void toggleFullKeys();
    Q_INVOKABLE void beginDrag();
    Q_INVOKABLE void endDrag();
    Q_INVOKABLE void redockWindow();

    void attachWindow(QQuickWindow *window);
    void showWindow();
    void hideWindow();
    void toggleWindowVisibility();

signals:
    void imeStateChanged();
    void pinnedChanged();
    void darkModeChanged();
    void halfSizeChanged();
    void fullKeysChanged();
    void glassOpacityChanged();
    void physicalRefractionChanged();
    void keyboardStateChanged();

private:
    void createTray();
    void updateTrayState();
    void updatePanelInset();
    void refreshWindowPosition();
    void applyWindowPosition();
    void setupRelativePointer();
    void handleRelativeMotion(double dx, double dy);
    static void relativeRegistryGlobal(void *data, wl_registry *registry, std::uint32_t name,
                                       const char *interface, std::uint32_t version);
    static void relativeRegistryGlobalRemove(void *data, wl_registry *registry,
                                             std::uint32_t name);
    static void relativePointerMotion(void *data, zwp_relative_pointer_v1 *relativePointer,
                                      std::uint32_t timeHi, std::uint32_t timeLo,
                                      std::int32_t dx, std::int32_t dy,
                                      std::int32_t dxUnaccel, std::int32_t dyUnaccel);
    QString autostartFilePath() const;
    bool writeAutostart(bool enabled);
    void setGlassOpacityLevel(int level);
    void updateKwinPhysicalRefraction();
    void exportKeyGeometry();
    void applyContrastModes();

    KeyInjector m_injector;
    ImeBridge m_ime;
    PhysicalKeyboardState m_physicalKeyboard;

    QPointer<QQuickWindow> m_window;
    QPointer<LayerShellQt::Window> m_layer;
    std::unique_ptr<BackgroundBlur> m_blur;

    QSystemTrayIcon *m_tray = nullptr;
    QMenu *m_trayMenu = nullptr;
    QAction *m_toggleAction = nullptr;
    QAction *m_pinAction = nullptr;
    QActionGroup *m_glassOpacityGroup = nullptr;

    QTimer m_panelTimer;
    QTimer m_glassRefractionTimer;
    QTimer m_contrastPollTimer;
    int m_bottomInset = 10;
    int m_windowX = 0;
    int m_windowY = 0;
    qreal m_dragAccumX = 0;
    qreal m_dragAccumY = 0;
    wl_display *m_waylandDisplay = nullptr;
    wl_registry *m_relativeRegistry = nullptr;
    wl_pointer *m_qtPointer = nullptr;
    zwp_relative_pointer_manager_v1 *m_relativePointerManager = nullptr;
    zwp_relative_pointer_v1 *m_relativePointer = nullptr;
    int m_relativePointerRetries = 0;
    bool m_positionApplied = false;
    bool m_manualPosition = false;
    bool m_dragging = false;
    bool m_dragMoved = false;
    bool m_trayAvailable = false;
    bool m_darkMode = false;
    bool m_ambientMotion = false;
    bool m_themeForcedByEnvironment = false;
    bool m_halfSize = false;
    bool m_fullKeys = false;
    int m_glassOpacityLevel = 2;
    bool m_physicalRefraction = false;
    bool m_physicalRefractionForced = false;

    QString m_keyGeometryGeneration;
    QByteArray m_keyGeometrySignature;
    QByteArray m_contrastFeedbackCache;
    QVector<QPointer<QQuickItem>> m_contrastItems;
};
