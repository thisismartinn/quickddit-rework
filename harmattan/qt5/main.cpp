#include "readinglist.h"
#include "oauth.h"
#include "relay.h"
#include <QGuiApplication>
#include <QQuickView>
#include <QQuickItem>
#include <QTimer>
#include <QQmlContext>
#include "launcher.h"
#include <QSslConfiguration>
#include "reader.h"

int main(int argc, char **argv)
{
    if (argc == 2 && QByteArray(argv[1]) == "--relay") return runRelay(argc, argv);
    qputenv("QSG_ATLAS_SIZE_LIMIT", "1");
    QGuiApplication app(argc, argv);
    app.setOrganizationName("Quickddit");
    app.setApplicationName("Quickddit");
    Launcher launcher;
    const auto result = launcher.start();
    if (result == Launcher::Resumed) return 0;
    if (result == Launcher::Failed) {
        qWarning("Could not connect to or start the Quickddit launcher socket");
        return 1;
    }
    auto tls = QSslConfiguration::defaultConfiguration();
    tls.setProtocol(QSsl::TlsV1_2OrLater);
    QSslConfiguration::setDefaultConfiguration(tls);
    OAuth oauth;
    ReadingList library;
    Reader feed, thread, search;
    search.setOAuth(&oauth);
    search.setProperty("api", true);
    feed.setOAuth(&oauth);
    thread.setOAuth(&oauth);
    QQuickView view;
    view.rootContext()->setContextProperty("readingList", &library);
    view.rootContext()->setContextProperty("reddit", &oauth);
    view.rootContext()->setContextProperty("feed", &feed);
    view.rootContext()->setContextProperty("searchReader", &search);
    view.rootContext()->setContextProperty("discussion", &thread);
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.setSource(QUrl("qrc:/main.qml"));
    if (view.status() == QQuickView::Error)
        return 1;
    // The Harmattan component caches a snapshot of the shared status pixmap.
    // Refresh after focus changes and recover from missed XDamage notifications
    // while visible. Leave taps, orientation and rendering to the native bar.
    for (auto item : view.rootObject()->findChildren<QQuickItem *>()) {
        if (!item->inherits("MDeclarativeStatusBar") ||
            item->metaObject()->indexOfMethod("queryPixmap()") < 0) continue;
        auto timer = new QTimer(item);
        timer->setInterval(10000);
        auto refresh = [item, &view] {
            if (view.isActive() && view.isExposed() && item->isVisible())
                QMetaObject::invokeMethod(item, "queryPixmap", Qt::QueuedConnection);
        };
        QObject::connect(timer, &QTimer::timeout, item, refresh);
        auto sync = [timer, refresh, &view] {
            if (!view.isActive() || !view.isVisible() || view.windowState() == Qt::WindowMinimized) {
                timer->stop();
                return;
            }
            refresh();
            timer->start();
        };
        QObject::connect(&view, &QWindow::activeChanged, item, sync);
        QObject::connect(&view, &QWindow::visibilityChanged, item, sync);
        sync();
        break;
    }
    view.showFullScreen();
    launcher.attach(&view);
    return app.exec();
}
