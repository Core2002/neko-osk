TEMPLATE = app
TARGET = neko-osk
VERSION = 1.3.0
CONFIG += c++17 release warn_on
CONFIG -= app_bundle

QT += quick gui core dbus widgets gui-private core-private

SOURCES += \
    src/main.cpp \
    src/appcontroller.cpp \
    src/keyinjector.cpp \
    src/imebridge.cpp \
    src/physicalkeyboard.cpp \
    src/backgroundblur.cpp \
    src/panelgeometry.cpp \
    src/protocols/fake-input-protocol.c \
    src/protocols/ext-background-effect-protocol.c \
    src/protocols/relative-pointer-protocol.c

HEADERS += \
    src/appcontroller.h \
    src/keyinjector.h \
    src/imebridge.h \
    src/physicalkeyboard.h \
    src/backgroundblur.h \
    src/panelgeometry.h \
    src/protocols/fake-input-client-protocol.h \
    src/protocols/ext-background-effect-client-protocol.h \
    src/protocols/relative-pointer-client-protocol.h

INCLUDEPATH += $$PWD/src

LIBS += -lLayerShellQtInterface -lwayland-client -lX11

RESOURCES += resources.qrc

OBJECTS_DIR = .obj
MOC_DIR = .moc
RCC_DIR = .rcc

DISTFILES += \
    protocols/fake-input.xml \
    protocols/ext-background-effect-v1.xml \
    protocols/relative-pointer-unstable-v1.xml
