#pragma once
#include <QProcessEnvironment>

inline QProcessEnvironment phoneEnvironment()
{
    auto env = QProcessEnvironment::systemEnvironment();
    // Native phone helpers use the device Qt 4 stack.
    for (const auto &key : env.keys()) {
        if (key.startsWith("QT_") || key.startsWith("QML") || key.startsWith("N9_")
            || key == "LD_LIBRARY_PATH" || key == "LD_PRELOAD" || key == "SSL_CERT_FILE"
            || key == "GIO_MODULE_DIR" || key == "FONTCONFIG_FILE")
            env.remove(key);
    }
    return env;
}
