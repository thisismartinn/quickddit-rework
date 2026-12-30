#include "reader.h"
#include <QGuiApplication>
#include <QDebug>
#include <QFile>
#define CHECK(x) do { if (!(x)) qFatal("Failed: %s", #x); } while (false)

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    const auto old = R"(
      <div class=" thing" data-fullname="t3_ad" data-promoted="true" data-permalink="/r/test/comments/ad/"><a class="title">Ad</a></div>
      <div class=" thing" data-fullname="t3_abc" data-author="amy" data-permalink="/r/test/comments/abc/title/" data-url="https://example.org/">
      <a class="title may-blank">Qt &amp; MeeGo</a></div>
      <div data-fullname="t1_reply" data-author="bob"><div class="md"><p>Works</p></div></div>
      <a href="?count=25&amp;after=t3_abc">next</a>)";
    auto feed = parsePage(old, false);
    CHECK(feed.valid && feed.rows.size() == 1 && feed.next == "t3_abc");
    CHECK(feed.rows.first().toMap()["title"] == "Qt & MeeGo");
    auto thread = parsePage(old, true);
    CHECK(thread.rows.size() == 2 && thread.rows.last().toMap()["body"] == "Works");
    const auto modern = R"(
      <shreddit-post id="t3_xyz" post-title="News" author="a" permalink="/r/test/comments/xyz/story/" content-href="file:///tmp/invalid">
      <div slot="text-body"><p>First post</p></div></shreddit-post>
      <shreddit-comment thingid="t1_123" author="b"><div slot="comment"><p>Hi!</p></div></shreddit-comment>)";
    thread = parsePage(modern, true);
    CHECK(thread.rows.size() == 2);
    CHECK(thread.rows.first().toMap()["path"] == "/r/test/comments/xyz/");
    CHECK(thread.rows.first().toMap()["url"].toString().isEmpty());
    CHECK(thread.rows.last().toMap()["body"] == "Hi!");
    auto atom = parsePage(R"(<feed xmlns="http://www.w3.org/2005/Atom"><entry>
      <id>t3_aa</id><title>Example</title><author><name>/u/a</name></author>
      <link href="https://www.reddit.com/r/test/comments/aa/one/"/></entry>
      <entry><id>t1_bb</id><content type="html">&lt;p&gt;Reply&lt;/p&gt;</content></entry></feed>)", true);
    CHECK(atom.valid && atom.rows.size() == 2 && atom.rows.last().toMap()["body"] == "Reply");
    CHECK(!parsePage("<feed><entry>", false).valid);
    CHECK(!parsePage("<html>Sign in</html>", false).valid);
    CHECK(!parsePage("<shreddit-post post-title='Bad' permalink='/r/x/../../x'>", false).valid);
    qInfo() << "Parser tests passed";
    if (argc > 1) {
        QFile input(argv[1]);
        CHECK(input.open(QIODevice::ReadOnly));
        auto result = parsePage(input.readAll(), argc > 2);
        qInfo() << "Readable:" << result.valid << "rows:" << result.rows.size();
        return result.valid ? 0 : 1;
    }
}
