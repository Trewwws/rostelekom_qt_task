cmake_minimum_required(VERSION 3.10)

project(rostelekom_qt_task LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt5 Qt6 REQUIRED COMPONENTS Widgets Sql)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Sql)

add_executable(rostelekom_qt_task
    src/main.cpp
    src/Database.h
    src/Database.cpp
    src/ShapeTableModel.h
    src/ShapeTableModel.cpp
    src/CountIconDelegate.h
    src/CountIconDelegate.cpp
    src/ShapeItem.h
    src/ShapeItem.cpp
    src/ConnectionItem.h
    src/ConnectionItem.cpp
    src/DiagramScene.h
    src/DiagramScene.cpp
    src/DiagramView.h
    src/DiagramView.cpp
    src/MainWindow.h
    src/MainWindow.cpp
)

target_link_libraries(rostelekom_qt_task PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Sql
)

if(QT_VERSION_MAJOR EQUAL 5 AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(rostelekom_qt_task PRIVATE -include limits)
endif()

if(MSVC)
    target_compile_options(rostelekom_qt_task PRIVATE /utf-8)
endif()
