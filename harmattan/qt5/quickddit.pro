TEMPLATE = app
TARGET = quickddit
QT += quick network dbus
CONFIG += c++17 qtquickcompiler
INCLUDEPATH += ../../src
SOURCES += main.cpp oauth.cpp relay.cpp reader.cpp parse.cpp ../../src/linkobject.cpp ../../src/thing.cpp
HEADERS += oauth.h reader.h relay.h
RESOURCES += qml.qrc
