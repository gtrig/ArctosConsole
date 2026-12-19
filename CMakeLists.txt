cmake_minimum_required(VERSION 3.16)
project(arctosconsole LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Quick)

qt_add_executable(arctosconsole
    src/main.cpp
    src/Pty.cpp
    src/SessionManager.cpp
    src/VTermBridge.cpp
    src/TerminalView.cpp
)

set_source_files_properties(src/qml/main.qml PROPERTIES QT_RESOURCE_ALIAS "qml/main.qml")
qt_add_resources(arctosconsole qml FILES src/qml/main.qml)

target_link_libraries(arctosconsole PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    vterm
    util
)

add_compile_definitions(_GNU_SOURCE)

install(TARGETS arctosconsole RUNTIME DESTINATION bin)
install(FILES qml/arctosconsole.desktop DESTINATION share/applications)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()