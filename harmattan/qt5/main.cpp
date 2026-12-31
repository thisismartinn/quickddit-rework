#include "oauth.h"
#include "relay.h"
#include <QGuiApplication>
#include <QQuickView>
#include <QQmlContext>
#include <QDBusConnection>
#include <QSslConfiguration>
#include "reader.h"

int main(int argc, char **argv)
{
    if (argc == 2 && QByteArray(argv[1]) == "--relay") return runRelay(argc, argv);
    qputenv("QSG_ATLAS_SIZE_LIMIT", "1");
    QGuiApplication app(argc, argv);
    app.setOrganizationName("Quickddit");
    app.setApplicationName("Quickddit");
    auto bus = QDBusConnection::sessionBus();
    if (bus.isConnected() && !bus.registerService("org.quickddit.Reader"))
        return 0;
    auto tls = QSslConfiguration::defaultConfiguration();
    tls.setProtocol(QSsl::TlsV1_2OrLater);
    QSslConfiguration::setDefaultConfiguration(tls);
    OAuth oauth;
    Reader feed, thread, search;
    search.setOAuth(&oauth);
    search.setProperty("api", true);
    feed.setOAuth(&oauth);
    thread.setOAuth(&oauth);
    QQuickView view;
    view.rootContext()->setContextProperty("reddit", &oauth);
    view.rootContext()->setContextProperty("feed", &feed);
    view.rootContext()->setContextProperty("searchReader", &search);
    view.rootContext()->setContextProperty("discussion", &thread);
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.setSource(QUrl("qrc:/main.qml"));
    if (view.status() == QQuickView::Error)
        return 1;
    view.showFullScreen();
    return app.exec();
}
