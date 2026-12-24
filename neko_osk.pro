TEMPLATE = app
TARGET = neko-osk
VERSION = 1.1.1
CONFIG += c++17 release warn_on
CONFIG -= app_bundle

QT += quick gui core dbus widgets gui-private core-private

SOURCES += \
    src/main.cpp \
    src/appcontroller.cpp \
    src/keyinjector.cpp \
    src/imebridge.cpp \
    src/backgroundblur.cpp \
    src/panelgeometry.cpp \
    src/protocols/fake-input-protocol.c \
    src/protocols/ext-background-effect-protocol.c \
    src/protocols/relative-pointer-protocol.c

HEADERS += \
    src/appcontroller.h \
    src/keyinjector.h \
    src/imebridge.h \
    src/backgroundblur.h \
    src/panelgeometry.h \
    src/protocols/fake-input-client-protocol.h \
    src/protocols/ext-background-effect-client-protocol.h \
    src/protocols/relative-pointer-client-protocol.h

INCLUDEPATH += $$PWD/src

LIBS += -lLayerShellQtInterface -lwayland-client

RESOURCES += resources.qrc

OBJECTS_DIR = .obj
MOC_DIR = .moc
RCC_DIR = .rcc

DISTFILES += \
    protocols/fake-input.xml \
    protocols/ext-background-effect-v1.xml \
    protocols/relative-pointer-unstable-v1.xml
