QT += gui network
CONFIG += console c++17
INCLUDEPATH += .. ../../../src
HEADERS += ../reader.h
SOURCES += smoke.cpp ../reader.cpp ../parse.cpp ../../../src/linkobject.cpp ../../../src/thing.cpp
