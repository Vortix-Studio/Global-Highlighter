cmake_minimum_required(VERSION 3.16)
project(global-highlighter LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Tipo di build" FORCE)
endif()

find_package(PkgConfig REQUIRED)

pkg_check_modules(GTK3 REQUIRED IMPORTED_TARGET gtk+-3.0)
pkg_check_modules(ATSPI REQUIRED IMPORTED_TARGET atspi-2)
pkg_check_modules(X11 REQUIRED IMPORTED_TARGET x11)
pkg_check_modules(XTST REQUIRED IMPORTED_TARGET xtst)

find_package(Threads REQUIRED)

add_executable(global-highlighter
    src/main.cpp
    src/atspi_text.cpp
    src/overlay_ui.cpp
    src/kbd_x11.cpp
)

target_include_directories(global-highlighter PRIVATE src)

target_compile_options(global-highlighter PRIVATE -Wall -Wextra)

target_link_libraries(global-highlighter PRIVATE
    PkgConfig::GTK3
    PkgConfig::ATSPI
    PkgConfig::X11
    PkgConfig::XTST
    Threads::Threads
)

install(TARGETS global-highlighter RUNTIME DESTINATION bin)
