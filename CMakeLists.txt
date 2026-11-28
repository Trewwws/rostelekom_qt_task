cmake_minimum_required(VERSION 3.16)

project(rostelekom_qt_task LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(rostelekom_qt_task
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp
)

target_link_libraries(rostelekom_qt_task PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
)
