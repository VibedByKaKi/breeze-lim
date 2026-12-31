cmake_minimum_required(VERSION 3.22)

# BREEZE_SOURCE_DIR, DBUSMENU_SOURCE_DIR and APPMENU_SOURCE_DIR are prepared by scripts/build.sh.
set(BREEZE_VERSION "6.8.4" CACHE STRING "Breeze version being extended")
set(PACKAGE_REVISION "0" CACHE STRING "Package revision")
project(breeze-lim VERSION ${BREEZE_VERSION} LANGUAGES CXX)

find_package(ECM 6.0 REQUIRED NO_MODULE)
list(APPEND CMAKE_MODULE_PATH ${ECM_MODULE_PATH})
include(KDEInstallDirs6)
include(ECMQtDeclareLoggingCategory)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets DBus Qml Quick)
find_package(KF6 REQUIRED COMPONENTS ColorScheme Config CoreAddons GuiAddons I18n IconThemes WindowSystem)
find_package(Plasma REQUIRED)
find_package(LibTaskManager REQUIRED)
find_package(KDecoration3 REQUIRED)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(dbusmenu_SRCS
    ${DBUSMENU_SOURCE_DIR}/dbusmenuimporter.cpp
    ${DBUSMENU_SOURCE_DIR}/dbusmenushortcut_p.cpp
    ${DBUSMENU_SOURCE_DIR}/dbusmenutypes_p.cpp
    ${DBUSMENU_SOURCE_DIR}/utils.cpp
)
ecm_qt_declare_logging_category(dbusmenu_SRCS HEADER debug.h
    IDENTIFIER DBUSMENUQT
    CATEGORY_NAME org.kde.libdbusmenuqt
    DEFAULT_SEVERITY Info
)
set_source_files_properties(${DBUSMENU_SOURCE_DIR}/com.canonical.dbusmenu.xml PROPERTIES
    NO_NAMESPACE true
    INCLUDE "dbusmenutypes_p.h"
    CLASSNAME DBusMenuInterface
)
qt_add_dbus_interface(dbusmenu_SRCS ${DBUSMENU_SOURCE_DIR}/com.canonical.dbusmenu.xml dbusmenu_interface)
add_library(dbusmenuqt STATIC ${dbusmenu_SRCS})
target_include_directories(dbusmenuqt PUBLIC ${DBUSMENU_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(dbusmenuqt PUBLIC Qt6::DBus Qt6::Widgets)

set(deco ${BREEZE_SOURCE_DIR}/kdecoration)
set(decoration_SRCS
    ${deco}/breezebutton.cpp
    ${deco}/breezedecoration.cpp
    ${deco}/breezesettingsprovider.cpp
    ${deco}/breezeexceptionlist.cpp
    ${BREEZE_SOURCE_DIR}/libbreezecommon/breezeboxshadowrenderer.cpp
    src/menubar.cpp
)
kconfig_add_kcfg_files(decoration_SRCS ${deco}/breezesettings.kcfgc)
add_library(breeze-lim MODULE ${decoration_SRCS})
set_target_properties(breeze-lim PROPERTIES PREFIX "" OUTPUT_NAME org.kde.breeze.lim)
target_compile_definitions(breeze-lim PRIVATE TRANSLATION_DOMAIN="breeze_kwin_deco")
target_include_directories(breeze-lim PRIVATE
    ${deco}
    ${BREEZE_SOURCE_DIR}/libbreezecommon
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_BINARY_DIR}
)
target_link_libraries(breeze-lim PRIVATE
    dbusmenuqt
    Qt6::DBus
    KF6::ColorScheme
    KF6::ConfigGui
    KF6::CoreAddons
    KF6::GuiAddons
    KF6::I18n
    KF6::IconThemes
    KDecoration3::KDecoration
)
install(TARGETS breeze-lim DESTINATION ${KDE_INSTALL_PLUGINDIR}/org.kde.kdecoration3)

# the Global Menu widget, for windows that do not show their menu in a title bar
set(CMAKE_INCLUDE_CURRENT_DIR ON)
add_subdirectory(${APPMENU_SOURCE_DIR} appmenu)

set(CPACK_GENERATOR DEB)
set(CPACK_PACKAGE_NAME breeze-lim)
set(CPACK_PACKAGE_VERSION "${BREEZE_VERSION}+${PACKAGE_REVISION}")
set(CPACK_PACKAGE_CONTACT "KaKi87 <KaKi87@proton.me>")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Breeze window decoration with a locally integrated menu")
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_SECTION kde)
include(CPack)
