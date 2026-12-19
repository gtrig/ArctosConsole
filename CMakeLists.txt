cmake_minimum_required(VERSION 3.16)
project(arctosconsole LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Quick)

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
    src/Pty.cpp
    src/SessionManager.cpp
    src/Settings.cpp
    src/VTermBridge.cpp
    src/TerminalView.cpp
)

set_source_files_properties(src/qml/main.qml PROPERTIES QT_RESOURCE_ALIAS "qml/main.qml")
set_source_files_properties(src/qml/settings.qml PROPERTIES QT_RESOURCE_ALIAS "qml/settings.qml")
set_source_files_properties(src/qml/widget.qml PROPERTIES QT_RESOURCE_ALIAS "qml/widget.qml")
qt_add_resources(arctosconsole qml FILES src/qml/main.qml src/qml/settings.qml src/qml/widget.qml)

target_link_libraries(arctosconsole PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    vterm
    util
    ${LayerShellQtInterface}
)

add_compile_definitions(_GNU_SOURCE)

install(TARGETS arctosconsole RUNTIME DESTINATION bin)
install(FILES qml/arctosconsole.desktop DESTINATION share/applications)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()