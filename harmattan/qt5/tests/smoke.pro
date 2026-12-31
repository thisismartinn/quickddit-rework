QT += gui network
CONFIG += console c++17
INCLUDEPATH += .. ../../../src
HEADERS += ../reader.h ../oauth.h
SOURCES += smoke.cpp ../oauth.cpp ../relay.cpp ../reader.cpp ../parse.cpp ../../../src/linkobject.cpp ../../../src/thing.cpp
SOURCES += ../qr/qrcodegen.cpp
