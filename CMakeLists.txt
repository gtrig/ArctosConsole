cmake_minimum_required(VERSION 3.16)
project(arctosconsole VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Quick Widgets DBus)

find_library(LayerShellQtInterface NAMES LayerShellQtInterface
    HINTS /usr/lib/x86_64-linux-gnu
    DOC "layer-shell-qt interface library")
if(NOT LayerShellQtInterface)
    find_file(LayerShellQtInterface libLayerShellQtInterface.so.6
        HINTS /usr/lib/x86_64-linux-gnu
        DOC "layer-shell-qt interface library (versioned)")
endif()
if(NOT LayerShellQtInterface)
    message(FATAL_ERROR "libLayerShellQtInterface not found (qml6-module-org-kde-layershell)")
endif()

qt_add_executable(arctosconsole
    src/main.cpp
    src/Controls.cpp
    src/GlobalShortcuts.cpp
    src/Log.cpp
    src/Pty.cpp
    src/SessionManager.cpp
    src/Settings.cpp
    src/VTermBridge.cpp
    src/TerminalView.cpp
    src/GlassPlate.cpp
    src/GlassPlate.h
)

set_source_files_properties(src/qml/main.qml PROPERTIES QT_RESOURCE_ALIAS "qml/main.qml")
set_source_files_properties(src/qml/settings.qml PROPERTIES QT_RESOURCE_ALIAS "qml/settings.qml")
set_source_files_properties(src/qml/BackgroundLayer.qml PROPERTIES QT_RESOURCE_ALIAS "qml/BackgroundLayer.qml")
qt_add_resources(arctosconsole qml FILES src/qml/main.qml src/qml/settings.qml src/qml/BackgroundLayer.qml)

file(GLOB ARCTOS_FONTS "${CMAKE_SOURCE_DIR}/fonts/*.ttf")
add_custom_command(TARGET arctosconsole POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:arctosconsole>/fonts"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${ARCTOS_FONTS} "$<TARGET_FILE_DIR:arctosconsole>/fonts/"
    COMMENT "Copying bundled terminal fonts")

target_link_libraries(arctosconsole PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::Widgets
    Qt6::DBus
    vterm
    util
    ${LayerShellQtInterface}
)

add_compile_definitions(_GNU_SOURCE)

include(GNUInstallDirs)
install(TARGETS arctosconsole RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES qml/arctosconsole.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
    RENAME io.arctosweblabs.ArctosConsole.desktop)
install(DIRECTORY fonts/ DESTINATION ${CMAKE_INSTALL_DATADIR}/arctosconsole/fonts
    FILES_MATCHING PATTERN "*.ttf")
install(FILES "fonts/MesloLGS NF License.txt"
    DESTINATION ${CMAKE_INSTALL_DOCDIR}
    RENAME MesloLGS-NF-License.txt)
install(FILES README.md DESTINATION ${CMAKE_INSTALL_DOCDIR})

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

execute_process(
    COMMAND dpkg --print-architecture
    OUTPUT_VARIABLE ARCTOS_DEB_ARCH
    OUTPUT_STRIP_TRAILING_WHITESPACE)
if(NOT ARCTOS_DEB_ARCH)
    set(ARCTOS_DEB_ARCH ${CMAKE_SYSTEM_PROCESSOR})
endif()

set(CPACK_GENERATOR DEB)
set(CPACK_PACKAGE_NAME arctosconsole)
set(CPACK_PACKAGE_VENDOR "ArctosWebLabs")
set(CPACK_PACKAGE_CONTACT "Γιώργος Τριγωνάκης <gtrig84@gmail.com>")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Drop-down terminal")
set(CPACK_PACKAGE_DESCRIPTION "Yakuake-style drop-down terminal for Ubuntu Wayland.")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE ${ARCTOS_DEB_ARCH})
set(CPACK_PACKAGE_FILE_NAME "arctosconsole_${PROJECT_VERSION}_${ARCTOS_DEB_ARCH}")
set(CPACK_PACKAGING_INSTALL_PREFIX /usr)
set(CPACK_STRIP_FILES ON)
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Γιώργος Τριγωνάκης <gtrig84@gmail.com>")
set(CPACK_DEBIAN_PACKAGE_SECTION utils)
set(CPACK_DEBIAN_PACKAGE_PRIORITY optional)
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_DEPENDS
    "qt6-wayland, qt6-svg-plugins, qml6-module-qtquick, qml6-module-qtquick-controls, qml6-module-qtquick-layouts, qml6-module-qtquick-window, qml6-module-qtquick-effects, qml6-module-org-kde-layershell")
set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "zsh")
include(CPack)
