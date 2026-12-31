#pragma once

#include <QLocalServer>
#include <QWindow>

class Launcher : public QObject {
public:
    enum Result { Primary, Resumed, Failed };
    Result start();
    void attach(QWindow *window);

private:
    void activate();
    QLocalServer server;
    QWindow *view = nullptr;
    bool pending = false;
};
