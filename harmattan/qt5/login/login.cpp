#include <QDeclarativeEngine>
#include <QApplication>
#include <QDeclarativeView>
#include <QDeclarativeContext>
#include <QGLWidget>
#include <QSocketNotifier>
#include <QUrl>
#include <QProcess>
#include <sys/resource.h>
#include <unistd.h>
#include "browserengine.h"
#include "webviewitem.h"

int main(int argc, char **argv)
{
    const rlimit noCore = {0, 0};
    setrlimit(RLIMIT_CORE, &noCore);
    // One line over the parent pipe. Never put OAuth state on the command line.
    QByteArray line;
    char c;
    while (line.size() < 4096 && read(0, &c, 1) == 1 && c != '\n')
        line.append(c);
    if (!line.startsWith("https://www.reddit.com/api/v1/authorize.compact?")
        || line.size() >= 4096 || line.contains('\r') || line.contains('\0'))
        return 2;

    QApplication app(argc, argv);
    QSocketNotifier parentPipe(0, QSocketNotifier::Read);
    QObject::connect(&parentPipe, SIGNAL(activated(int)), &app, SLOT(quit()));
    qmlRegisterType<WebViewItem>("com.webmee", 1, 0, "WebView");
    BrowserEngine browser;
    QDeclarativeView window;
    window.setViewport(new QGLWidget);
    window.setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    window.setAttribute(Qt::WA_OpaquePaintEvent);
    window.setAttribute(Qt::WA_NoSystemBackground);
    window.viewport()->setAttribute(Qt::WA_OpaquePaintEvent);
    window.viewport()->setAttribute(Qt::WA_NoSystemBackground);
    window.viewport()->setAttribute(Qt::WA_AcceptTouchEvents);
    window.rootContext()->setContextProperty("engine", &browser);
    window.rootContext()->setContextProperty("approvalUrl", QString::fromLatin1(line));
    QObject::connect(window.engine(), SIGNAL(quit()), &app, SLOT(quit()));
    window.setSource(QUrl("qrc:/Login.qml"));
    if (!window.rootObject()) return 3;
    WebViewItem *web = window.rootObject()->findChild<WebViewItem *>("reddit");
    if (!web) return 4;
    QObject::connect(web, SIGNAL(surfaceSizeChanged(QSize)), &browser, SLOT(setViewportSize(QSize)));
    QObject::connect(web, SIGNAL(touched(QString,int,int,int)), &browser, SLOT(sendTouch(QString,int,int,int)));
    QObject::connect(web, SIGNAL(scaleRequested(double)), &browser, SLOT(setSurfaceScale(double)));
    QObject::connect(&browser, SIGNAL(surfaceResized(QSize)), web, SLOT(setSurfaceSize(QSize)));
    QObject::connect(&browser, SIGNAL(engineWindowChanged(qulonglong)), web, SLOT(setEngineWindow(qulonglong)));
    QObject::connect(&browser, SIGNAL(frameReady()), web, SLOT(frameReady()));
    QObject::connect(&browser, SIGNAL(webProcessCrashed()), &app, SLOT(quit()));
    window.showFullScreen();
    browser.setViewportSize(QSize(web->width(), web->height()));
    browser.setParentWindow(window.winId());
    browser.startEngine();
    QProcess *child = browser.findChild<QProcess *>();
    if (!child) return 5;
    QObject::connect(child, SIGNAL(finished(int)), &app, SLOT(quit()));
    QObject::connect(child, SIGNAL(error(QProcess::ProcessError)), &app, SLOT(quit()));
    int result = app.exec();
    if (child->state() != QProcess::NotRunning) {
        child->closeWriteChannel();
        if (!child->waitForFinished(1000)) child->kill();
    }
    return result;
}
