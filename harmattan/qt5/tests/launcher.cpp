#include "../launcher.h"
#include <QGuiApplication>
#include <QThread>

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    app.setApplicationName("QuickdditLauncherTest");
    Launcher launcher;
    auto result = launcher.start();
    if (result == Launcher::Resumed) return 0;
    if (result != Launcher::Primary) return 1;
    // Hold the app before its first frame to exercise simultaneous launches.
    QThread::msleep(250);
    QWindow window;
    window.setTitle("Quickddit test thread");
    window.showFullScreen();
    launcher.attach(&window);
    return app.exec();
}
