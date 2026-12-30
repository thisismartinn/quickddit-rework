#include "reader.h"
#include <QGuiApplication>
#include <QTemporaryDir>
#include <QDir>
#include <QFile>
#include <QDebug>
#include <QTimer>
#include <QSslSocket>

int main(int argc, char **argv)
{
    QTemporaryDir home;
    if (!home.isValid()) return 1;
    qputenv("HOME", home.path().toUtf8());
    qputenv("XDG_CONFIG_HOME", home.path().toUtf8());
    QGuiApplication app(argc, argv);
    app.setOrganizationName("Quickddit");
    Reader reader;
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
