cmake_minimum_required(VERSION 3.25)
project(neko-liquidglass VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# This is a system KWin effect. Install into the Qt plugin directory that KWin
# scans; /usr is the right default for the Arch package layout.
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "/usr" CACHE PATH "Install prefix" FORCE)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Quick Widgets DBus)
find_package(KF6Config REQUIRED)
find_package(KF6CoreAddons REQUIRED)
find_library(KWIN_LIBRARY NAMES kwin REQUIRED)
find_path(KWIN_INCLUDE_DIR NAMES effect/effect.h REQUIRED
          PATHS /usr/include/kwin /usr/include/KWin)
find_path(KCONFIG_INCLUDE_DIR NAMES kconfig_version.h REQUIRED
          PATHS /usr/include/KF6/KConfig /usr/include/KConfig)

add_library(neko-liquidglass MODULE
    src/main.cpp
    src/nekoLiquidGlassEffect.cpp
    src/nekoLiquidGlassEffect.h
    src/nekoLiquidGlassFactory.h
    src/neko_liquidglass.qrc
    src/metadata.json
)

target_include_directories(neko-liquidglass PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${KWIN_INCLUDE_DIR}
    ${KCONFIG_INCLUDE_DIR}
)

target_link_libraries(neko-liquidglass PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::Widgets
    Qt6::DBus
    KF6::ConfigCore
    KF6::CoreAddons
    ${KWIN_LIBRARY}
)

set_target_properties(neko-liquidglass PROPERTIES
    PREFIX ""
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins/kwin/effects/plugins"
)

include(GNUInstallDirs)
install(TARGETS neko-liquidglass
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}/qt6/plugins/kwin/effects/plugins"
)
