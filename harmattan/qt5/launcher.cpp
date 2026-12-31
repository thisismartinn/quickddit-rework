#include "launcher.h"
#include <QDir>
#include <QLocalSocket>
#include <QLockFile>
#include <QStandardPaths>

Launcher::Result Launcher::start()
{
    // Serialize the probe and bind so rapid taps cannot create two readers.
    // The socket also works when the launcher has no session bus environment.
    const auto dir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    if (dir.isEmpty() || !QDir().mkpath(dir)) return Failed;
    const auto path = dir + "/launcher";
    QLockFile startup(path + ".lock");
    if (!startup.tryLock(3000)) return Failed;

    QLocalSocket existing;
    existing.connectToServer(path);
    if (existing.waitForConnected(1000)) return Resumed;
    if (existing.error() == QLocalSocket::ConnectionRefusedError) {
        // The process died without unlinking its socket.
        if (!QLocalServer::removeServer(path)) return Failed;
    } else if (existing.error() != QLocalSocket::ServerNotFoundError) {
        return Failed;
    }

    server.setSocketOptions(QLocalServer::UserAccessOption);
    connect(&server, &QLocalServer::newConnection, this, [this] {
        while (auto peer = server.nextPendingConnection()) peer->deleteLater();
        activate();
    });
    return server.listen(path) ? Primary : Failed;
}

void Launcher::attach(QWindow *window)
{
    view = window;
    if (pending) activate();
}

void Launcher::activate()
{
    pending = !view;
    if (!view) return;
    if (!view->isVisible() || view->windowState() == Qt::WindowMinimized)
        view->showFullScreen();
    view->raise();
    view->requestActivate();
}
