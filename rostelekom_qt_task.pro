QT += core gui widgets sql

CONFIG += c++17

TARGET = rostelekom_qt_task
TEMPLATE = app

gcc|clang:lessThan(QT_MAJOR_VERSION, 6): QMAKE_CXXFLAGS += -include limits
msvc: QMAKE_CXXFLAGS += /utf-8

SOURCES += \
    src/main.cpp \
    src/Database.cpp \
    src/ShapeTableModel.cpp \
    src/CountIconDelegate.cpp \
    src/ShapeItem.cpp \
    src/ConnectionItem.cpp \
    src/DiagramScene.cpp \
    src/DiagramView.cpp \
    src/MainWindow.cpp

HEADERS += \
    src/Database.h \
    src/ShapeTableModel.h \
    src/CountIconDelegate.h \
    src/ShapeItem.h \
    src/ConnectionItem.h \
    src/DiagramScene.h \
    src/DiagramView.h \
    src/MainWindow.h
