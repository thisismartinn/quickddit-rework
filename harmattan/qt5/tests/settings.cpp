#include "reader.h"
#include "readinglist.h"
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
    Reader discussion;
    discussion.setProperty("offline", true);
    discussion.load("/r/test/");
    if (!discussion.threadLink().isEmpty()) qFatal("Listing shared as a thread");
    discussion.load("/r/test/comments/abc/");
    discussion.copyThread();
    if (app.clipboard()->text() != "https://www.reddit.com/r/test/comments/abc/")
        qFatal("Wrong discussion link");
    discussion.setCollapseReplies(false);
    if (Reader().collapseReplies()) qFatal("Reply preference lost");
    discussion.setCollapseReplies(true);
    ReadingList library;
    const QString path = "/r/test/comments/abc/";
    library.visit(path, "First");
    library.visit(path, "Updated");
    library.toggleBookmark(path, "Post");
    library.visit("https://example.org", "Invalid");
    library.setRecording(false);
    library.visit("/r/test/comments/xyz/", "Paused");
    ReadingList restored;
    if (restored.recording() || restored.history().size() != 1 ||
        restored.history().first().toMap()["title"] != "Updated" ||
        !restored.visited().contains(path) || restored.bookmarks().size() != 1)
        qFatal("Reading list restore failed");
    library.clearHistory();
    if (!ReadingList().history().isEmpty() || ReadingList().bookmarks().size() != 1)
        qFatal("Clearing history affected bookmarks");
    library.toggleBookmark(path, "Post");
    if (!ReadingList().bookmarks().isEmpty()) qFatal("Bookmark removal failed");
    library.setRecording(true);
    library.visit(path, "Post");
    QQuickView view;
    view.rootContext()->setContextProperty("readingList", &library);
    const auto rows = parseReddit(R"([{"kind":"Listing","data":{"children":[{"kind":"t3","data":{"title":"Post","permalink":"/r/test/comments/abc/"}}]}},
        {"data":{"children":[{"kind":"t1","data":{"author":"One","body":"Parent","replies":{"data":{"children":[
        {"kind":"t1","data":{"author":"Two","body":"Child","replies":{"data":{"children":[
        {"kind":"t1","data":{"author":"Three","body":"Grandchild"}}]}}}}]}}}},
        {"kind":"t1","data":{"author":"Four","body":"Sibling with a long comment that wraps over several lines on the Nokia N9 display."}}]}}])", true).rows;
    if (rows.size() != 5) qFatal("Invalid thread fixture");
    view.rootContext()->setContextProperty("threadRows", rows);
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
    auto viewer = control("viewer");
    auto point = [&](int dx) {
        return viewer->mapToScene(viewer->boundingRect().center() + QPointF(dx, 0)).toPoint();
    };
    auto device = QTest::createTouchDevice();
    QTest::touchEvent(&view, device).press(0,point(-40)).press(1,point(40));
    for (int d : {65, 100, 155, 190}) {
        QTest::qWait(70);
        QTest::touchEvent(&view, device).move(0,point(-d)).move(1,point(d));
    }
    QTest::touchEvent(&view, device).release(0,point(-190)).release(1,point(190));
    QTest::qWait(200);
    qInfo() << "Pinch scale" << viewer->property("zoom");
    if (viewer->property("zoom").toReal() <= 1) qFatal("Pinch failed");
    QTest::mousePress(&view,Qt::LeftButton,Qt::NoModifier,point(0));
    QTest::mouseMove(&view,point(100),80);
    QTest::mouseRelease(&view,Qt::LeftButton,Qt::NoModifier,point(100));
    if (viewer->property("shiftX").toReal() <= 0) qFatal("Pan failed");
    if (viewer->property("position").toInt() != 1) qFatal("Panning changed photos");
    QTest::qWait(600);
    QTest::mouseDClick(&view,Qt::LeftButton,Qt::NoModifier,point(0));
    QTest::qWait(600);
    if (viewer->property("zoom").toReal() != 1 || viewer->property("shiftX").toReal() != 0)
        qFatal("Double tap reset failed");
    auto swipe = [&](int dx, int expected) {
        QTest::mousePress(&view,Qt::LeftButton,Qt::NoModifier,point(0));
        QTest::mouseMove(&view,point(dx),80);
        QTest::mouseRelease(&view,Qt::LeftButton,Qt::NoModifier,point(dx));
        QTest::qWait(450);
        if (viewer->property("position").toInt() != expected || root->property("inlineIndex").toInt() != expected)
            qFatal("Gallery swipe failed at %d", expected);
    };
    swipe(-130, 2);
    swipe(-130, 2);
    swipe(120, 1);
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
    QMetaObject::invokeMethod(root, "showThread");
    QTest::qWait(800);
    auto checkBranches = [&](int expected) {
        QTest::qWait(250);
        QVariant result;
        QMetaObject::invokeMethod(root, "branchMask", Q_RETURN_ARG(QVariant, result));
        if (result.toInt() != expected) qFatal("Branches %d expected %d",result.toInt(),expected);
    };
    checkBranches(9);
    QMetaObject::invokeMethod(root, "expandParent");
    checkBranches(15);
    QMetaObject::invokeMethod(root, "hideChild");
    checkBranches(11);
    QMetaObject::invokeMethod(root, "expandParent");
    checkBranches(9);
    QMetaObject::invokeMethod(root, "expandParent");
    QMetaObject::invokeMethod(root, "prepareJump");
    QTest::qWait(350);
    QVariant jumped;
    QMetaObject::invokeMethod(root, "jump", Q_RETURN_ARG(QVariant, jumped));
    if (!jumped.toBool()) qFatal("Next parent failed");
    QTest::qWait(400);
    QVariant first;
    QMetaObject::invokeMethod(root, "firstRow", Q_RETURN_ARG(QVariant, first));
    if (first.toInt() != 4) qFatal("Expected top-level sibling, found %d",first.toInt());
    QMetaObject::invokeMethod(root, "showLibrary");
    QTest::qWait(700);
    qInfo() << "Settings, clipboard, zoom, gallery, reply navigation and reading list tests passed";
    return 0;
}
