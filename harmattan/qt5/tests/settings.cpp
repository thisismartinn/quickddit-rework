#include "reader.h"
#include "oauth_test.h"
#include <QGuiApplication>
#include <QQuickView>
#include <QQuickItem>
#include <QQmlContext>
#include <QTemporaryDir>
#include <QClipboard>
#include <QScreen>
#include <QTest>

int main(int argc, char **argv)
{
    QTemporaryDir dir;
    if (!dir.isValid()) return 1;
    qputenv("XDG_CONFIG_HOME", dir.path().toUtf8());
    QGuiApplication app(argc, argv);
    app.setOrganizationName("QuickdditTests");
    app.setApplicationName("Settings");
    FakeReddit fake;
    fake.grants = 2;
    fake.expectedRedirect = "http://127.0.0.1:8080";
    OAuth auth(nullptr, &fake);
    if (!auth.configure("sample_id", fake.expectedRedirect)) return 1;
    QQuickView view;
    view.rootContext()->setContextProperty("reddit", &auth);
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.setSource(QUrl::fromLocalFile(QFileInfo("tests/settings.qml").absoluteFilePath()));
    if (!view.rootObject()) return 2;
    view.resize(app.primaryScreen()->size());
    view.show();
    QTest::qWait(900);
    auto root = view.rootObject();
    // The slim SDK omits the toolbar background that normally sets its height.
    for (auto item : root->findChildren<QQuickItem *>()) {
        if (item->property("source").toUrl().path().contains("toolbar-portrait") && item->height() < 2)
            item->setHeight(72);
    }
    QTest::qWait(350);
    auto prefs = root->findChild<QQuickItem *>("prefs");
    if (!prefs) return 3;
    qInfo() << "size" << root->size() << prefs->size();
    auto tap = [&](const QString &name, int x = -1, int y = -1) {
        auto item = root->findChild<QQuickItem *>(name);
        if (!item || !item->isVisible() || !item->isEnabled()) qFatal("Unavailable: %s", qPrintable(name));
        const auto pos = item->mapToScene(QPointF(x < 0 ? item->width()/2 : x, y < 0 ? item->height()/2 : y)).toPoint();
        qInfo() << "tap" << name << pos;
        if (!QRect(QPoint(),view.size()).contains(pos)) qFatal("Off screen");
        QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier, pos);
        QTest::qWait(550);
    };
    tap("sourceRow", 42);
    auto control = [&](const QString &name) {
        auto item = root->findChild<QQuickItem *>(name);
        if (!item) qFatal("Missing control: %s", qPrintable(name));
        return item;
    };
    auto choose = [&](const QString &label) {
        auto items = root->childItems();
        for (int i=0; i<items.size(); ++i) {
            auto item = items.at(i);
            items.append(item->childItems());
            if (item->isVisible() && item->property("text").toString() == label) {
                QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier,
                                  item->mapToScene(item->boundingRect().center()).toPoint());
                QTest::qWait(700);
                return;
            }
        }
        qFatal("Source picker failed to open");
    };
    auto checkSource = [&] {
        if (prefs->property("currentSource") != "API") qFatal("Unexpected source change");
        for (auto name : {"sources","confirmRedlib","removeApi"})
            if (control(name)->isVisible() || control(name)->isEnabled()) qFatal("Dialog still interactive");
    };
    choose("Reddit API");
    checkSource();
    tap("sourceRow");
    choose("Redlib");
    if (!control("confirmRedlib")->isVisible() || prefs->property("currentSource") != "API")
        qFatal("Source changed before confirmation");
    QMetaObject::invokeMethod(control("confirmRedlib"), "reject");
    QTest::qWait(650);
    checkSource();
    tap("wifiRow", 32, 24);
    if (prefs->property("method") != "wifi") qFatal("Wi-Fi row missed");
    tap("settingsBack");
    checkSource();
    tap("qrRow", 32, 24);
    const auto login = auth.loginUrl();
    if (login.isEmpty()) qFatal("QR row missed");
    auto centre = [&](const QString &name) {
        auto item = control(name);
        return item->mapToItem(prefs, item->boundingRect().center());
    };
    const auto back = centre("settingsBack"), next = centre("pasteLink");
    if (back.x() > 80 || next.x() < prefs->width()-110 || qAbs(back.y()-next.y()) > 2)
        qFatal("Toolbar misaligned");
    const auto image = control("qrImage");
    if (centre("copyLink").y() >= centre("qrImage").y() ||
        centre("qrImage").y() + image->height()/2 > prefs->height())
        qFatal("Copy link or QR image outside the page");
    QMetaObject::invokeMethod(root, "showPhoto");
    QTest::qWait(900);
    if (!control("viewer")->isVisible() || root->property("showStatusBar").toBool() ||
        prefs->property("orientationLock") == control("viewer")->property("orientationLock"))
        qFatal("Viewer must allow rotation");
    tap("closePhoto");
    QTest::qWait(700);
    if (!root->property("inPortrait").toBool() || !root->property("showStatusBar").toBool())
        qFatal("Portrait not restored");
    tap("copyLink");
    if (app.clipboard()->text() != login) qFatal("Copy link failed");
    tap("pasteLink");
    if (!prefs->property("paste").toBool()) qFatal("Missing paste step");
    tap("settingsBack");
    checkSource();
    if (auth.loginUrl()!=login || prefs->property("paste").toBool()) qFatal("Back lost QR session");
    tap("pasteLink");
    app.clipboard()->setText("http://127.0.0.1:8080/?state=wrong&code=example");
    tap("clipboard");
    if (control("finishLogin")->isEnabled()) qFatal("Wrong state accepted");
    const auto state = QUrlQuery(QUrl(login)).queryItemValue("state");
    app.clipboard()->setText("127.0.0.1:8080/?state=" + state + "&amp;code=example#_");
    tap("clipboard");
    if (!control("finishLogin")->isEnabled()) qFatal("Valid return link refused");
    tap("finishLogin");
    checkSource();
    if (!auth.signedIn() || auth.username()!="N9_Reader" || !prefs->property("success").toBool())
        qFatal("Sign-in did not finish");
    qInfo() << "Settings tap tests passed";
    return 0;
}
