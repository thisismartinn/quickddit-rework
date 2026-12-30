#include "relay.h"
#include <QCoreApplication>
#include <QLocalServer>
#include <QLocalSocket>
#include <QLockFile>
#include <QElapsedTimer>
#include <poll.h>
#include <cstdio>
#include <memory>
#include <sys/stat.h>

// One line per request and response over a dedicated non-PTY SSH session.
// Serial processing preserves the request/response pairing after cancellation.
int runRelay(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    umask(0077);
    QLockFile lock(relayPath() + ".lock");
    lock.setStaleLockTime(0);
    if (!lock.tryLock()) return 1;
    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    QLocalServer::removeServer(relayPath());
    if (!server.listen(relayPath())) return 1;
    QByteArray line(5 * 1024 * 1024 + 2, 0);
    for (;;) {
        pollfd input = {0, POLLIN, 0};
        if (poll(&input, 1, 0) > 0) return 0; // SSH closed or out of sync
        bool expired = false;
        if (!server.waitForNewConnection(500, &expired)) {
            if (expired) continue;
            return 1;
        }
        std::unique_ptr<QLocalSocket> client(server.nextPendingConnection());
        if (!client) continue;
        QElapsedTimer timer;
        timer.start();
        while (!client->canReadLine() && client->bytesAvailable() < 512 &&
               timer.elapsed() < 3000 && client->waitForReadyRead(3000)) {}
        if (!client->canReadLine() || client->bytesAvailable() > 512) continue;
        const auto request = client->readLine();
        if (fwrite(request.constData(), 1, request.size(), stdout) != size_t(request.size())
            || fflush(stdout) != 0) return 1;
        if (!fgets(line.data(), line.size(), stdin)) return 0;
        const int length = int(strlen(line.constData()));
        if (!length || line.at(length - 1) != '\n') return 1;
        client->write(line.constData(), length);
        while (client->bytesToWrite() && client->waitForBytesWritten(5000)) {}
    }
}
