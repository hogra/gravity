cmake_minimum_required(VERSION 3.16)
project(GravityCoursework LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Core Gui)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Core Gui)

set(PROJECT_SOURCES
        main.cpp
        mainwindow.cpp
        mainwindow.h
        simulationwidget.cpp
        simulationwidget.h
        star.cpp
        star.h
)

add_executable(GravityCoursework ${PROJECT_SOURCES})

target_link_libraries(GravityCoursework PRIVATE
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Gui
)

if(WIN32)
    set_property(TARGET GravityCoursework PROPERTY WIN32_EXECUTABLE OFF)
endif()