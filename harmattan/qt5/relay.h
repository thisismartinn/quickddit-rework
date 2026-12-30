#pragma once
#include <QDir>

inline QString relayPath() {
    return QDir::homePath() + "/.quickddit-reader.sock";
}

int runRelay(int argc, char **argv);
