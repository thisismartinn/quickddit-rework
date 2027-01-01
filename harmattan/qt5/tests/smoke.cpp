#include "reader.h"
#include "session_test.h"
#include "relay.h"
#include <QGuiApplication>
#include <QTemporaryDir>
#include <QDir>
#include <QFile>
#include <QDebug>
#include <QTimer>
#include <QSslSocket>

int main(int argc, char **argv)
{
    if (argc == 3 && QByteArray(argv[1]) == "--session-child") {
        QGuiApplication child(argc, argv);
        child.setOrganizationName("QuickdditSessionTest");
        return sessionTest(argv[2]);
    }
    if (argc == 2 && QByteArray(argv[1]) == "--relay")
        return runRelay(argc, argv);
    const bool paired = argc == 2 && QByteArray(argv[1]) == "--paired";
    QTemporaryDir home;
    if (!home.isValid()) return 1;
    if (!paired) qputenv("HOME", home.path().toUtf8());
    qputenv("XDG_CONFIG_HOME", home.path().toUtf8());
    QGuiApplication app(argc, argv);
    app.setOrganizationName("Quickddit");
    if (app.arguments().contains("--sessions")) {
        for (QString step : {"login-retry", "login-refused", "login-denied", "save", "restore", "denied", "revoked", "delete-failure", "blocked"}) {
            if (QProcess::execute(app.applicationFilePath(), {"--session-child", step})) {
                qWarning() << "Session test failed" << step;
                return 1;
            }
        }
        qInfo() << "Connection refusal, code rejection, save verification, relaunch, fallback, retry and sign-out passed";
        return 0;
    }
    if (app.arguments().contains("--oauth")) return oauthTest();
    if (argc == 5 && app.arguments().at(1) == "--wifi") return wifiTest(argv[2], argv[3], argv[4]);
    Reader reader;
    if (paired) {
        int step = 0;
        reader.setProperty("desktop", true);
        QObject::connect(&reader, &Reader::changed, [&] {
            if (reader.busy()) return;
            auto items = reader.rows();
            if (!reader.message().isEmpty() || items.isEmpty()) {
                qWarning() << reader.message();
                app.exit(1);
                return;
            }
            if (step++ == 0) {
                if (items.size() != 1 || !reader.more()) return app.exit(1);
                reader.load("/r/technology/", true);
            } else if (step == 2) {
                if (items.size() != 2 || items.last().toMap()["title"] != "Second") return app.exit(1);
                reader.load(items.first().toMap()["path"].toString());
            } else {
                app.exit(items.size() == 2 && items.last().toMap()["body"] == "Reply" ? 0 : 1);
            }
        });
        QTimer::singleShot(0, [&] { reader.load("/r/technology/"); });
        QTimer::singleShot(10000, [&] { app.exit(1); });
        return app.exec();
    }
    if (app.arguments().contains("--redlib")) {
        reader.setProperty("redlib", true);
        int step = 0, count = 0;
        QString thread;
        QObject::connect(&reader, &Reader::changed, [&] {
            if (reader.busy()) return;
            auto rows = reader.rows();
            qInfo() << step << reader.message() << rows.size() << "entries";
            if (!reader.message().isEmpty() || rows.isEmpty()) return app.exit(1);
            if (step++ == 0) {
                thread = rows.first().toMap()["path"].toString();
                count = rows.size();
                if (thread.isEmpty() || !reader.more()) return app.exit(1);
                reader.load("/r/technology/", true);
            } else if (step == 2) {
                if (rows.size() <= count) return app.exit(1);
                reader.load(thread);
            } else {
                app.exit(rows.size() > 1 && !rows.last().toMap()["body"].toString().isEmpty() ? 0 : 1);
            }
        });
        QTimer::singleShot(0, [&] { reader.load("/r/technology/"); });
        return app.exec();
    }
    if (app.arguments().contains("--live")) {
        qInfo() << QSslSocket::sslLibraryVersionString();
        QObject::connect(&reader, &Reader::changed, [&] {
            if (reader.busy()) return;
            qInfo() << reader.message() << reader.rows().size() << "entries";
            app.exit(reader.rows().isEmpty() ? 1 : 0);
        });
        QTimer::singleShot(0, [&] { reader.load("/r/technology/"); });
        return app.exec();
    }
    if (reader.useRedlibOnStart()) return 1;
    reader.rememberRedlib(true);
    if (!Reader().useRedlibOnStart()) return 1;
    reader.rememberRedlib(false);
    if (reader.useRedlibOnStart()) return 1;
    QString folder = home.path() + "/MyDocs/Quickddit/";
    if (!QDir().mkpath(folder)) return 1;
    for (QString name : {"technology.html", "n9test.html"})
        if (!QFile::copy(name, folder + name)) return 1;
    if (!reader.setProperty("offline", true)) return 1;
    reader.load("/r/technology/");
    if (reader.busy() || reader.rows().size() != 1) return 1;
    reader.load(reader.rows().first().toMap()["path"].toString());
    if (reader.rows().size() != 2 || !reader.message().isEmpty()) return 1;
    reader.load("/r/missing/");
    if (reader.message().isEmpty() || !reader.rows().isEmpty()) return 1;
    qInfo() << "Saved feed, discussion and missing file checks passed";
}
