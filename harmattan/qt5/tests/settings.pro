TEMPLATE = app
TARGET = settings-test
QT += quick network testlib
CONFIG += c++17
INCLUDEPATH += .. ../../../src
SOURCES += settings.cpp ../oauth.cpp ../qr/qrcodegen.cpp ../reader.cpp ../relay.cpp ../parse.cpp ../../../src/linkobject.cpp ../../../src/thing.cpp
HEADERS += ../oauth.h ../reader.h
