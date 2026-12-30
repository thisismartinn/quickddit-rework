TEMPLATE = app
TARGET = quickddit
QT += quick network dbus
CONFIG += c++17 qtquickcompiler
INCLUDEPATH += ../../src
SOURCES += main.cpp reader.cpp parse.cpp ../../src/linkobject.cpp ../../src/thing.cpp
HEADERS += reader.h
RESOURCES += qml.qrc
