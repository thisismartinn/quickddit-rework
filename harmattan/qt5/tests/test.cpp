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
      <shreddit-post id="t3_xyz" post-title="News" score="42" comment-count="0" author="a" permalink="/r/test/comments/xyz/story/" content-href="file:///tmp/invalid">
      <div slot="text-body"><p>First post</p></div></shreddit-post>
      <shreddit-comment thingid="t1_123" author="b"><div slot="comment"><p>Hi!</p></div></shreddit-comment>)";
    thread = parsePage(modern, true);
    CHECK(thread.rows.size() == 2);
    CHECK(thread.rows.first().toMap()["path"] == "/r/test/comments/xyz/");
    CHECK(thread.rows.first().toMap()["score"] == 42 && thread.rows.first().toMap()["commentsCount"] == 0);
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
    CHECK(!parseRedlib("<html>Access denied</html>", false).valid);
    const QByteArray api = R"({"kind":"Listing","data":{"after":"t3_abc","children":[
        {"kind":"t3","data":{"title":"Hello","name":"t3_abc","score":24,"num_comments":2,
        "permalink":"/r/test/comments/abc/title/","author":"amy","url":"file:///etc/passwd"}}]}})";
    auto front = parseReddit(api, false);
    CHECK(front.valid && front.rows.size() == 1 && front.next == "t3_abc");
    CHECK(front.rows.first().toMap()["score"] == 24 && front.rows.first().toMap()["url"].toString().isEmpty());
    const QByteArray tree = R"({"kind":"Listing","data":{"children":[{"kind":"t1","data":{"body":"Hi",
        "replies":{"data":{"children":[{"kind":"t1","data":{"body":"Reply","replies":""}}]}}}}]}})";
    auto conversation = parseReddit("[" + api + "," + tree + "]", true);
    CHECK(conversation.valid && conversation.rows.size() == 3 && conversation.rows.last().toMap()["depth"] == 1);
    CHECK(conversation.rows[1].toMap()["replyCount"].toInt() == 1);
    CHECK(conversation.rows[2].toMap()["parents"].toList() == QVariantList{1});
    CHECK(!parseReddit("{}", false).valid && !parseReddit("[]", true).valid);
    CHECK(front.rows.first().toMap()["commentsCount"] == 2);
    const QByteArray media = R"json({"kind":"Listing","data":{"children":[{"kind":"t3","data":{
        "title":"Pictures","permalink":"/r/test/comments/abc/","selftext":"**Hi** [safe](/r/test/) [bad](file:///tmp/a)",
        "hide_score":true,"spoiler":true,"thumbnail":"https://i.redd.it/thumb.jpg",
        "gallery_data":{"items":[{"media_id":"b","caption":"first"},{"media_id":"a"}]},
        "media_metadata":{"a":{"e":"Image","s":{"x":800,"u":"https://i.redd.it/a.jpg"}},
        "b":{"e":"Image","p":[{"x":120,"u":"https://i.redd.it/s.jpg"},{"x":640,"u":"https://preview.redd.it/b.jpg?a=1&amp;b=2"},
        {"x":480,"u":"https://other.example/b.jpg"}],"s":{"x":1200,"u":"https://i.redd.it/b.jpg"}}}
    }}]}})json";
    const auto gallery = parseReddit("[" + media + "," + tree + "]", true).rows.first().toMap();
    const auto photos = gallery["photos"].toList();
    CHECK(gallery["concealed"].toBool() && gallery["thumbnailUrl"].toString().isEmpty());
    CHECK(gallery["isScoreHidden"].toBool() && photos.size() == 2);
    CHECK(photos.first().toMap()["src"] == "https://preview.redd.it/b.jpg?a=1&b=2");
    CHECK(photos.first().toMap()["large"] == "https://i.redd.it/b.jpg");
    CHECK(photos.first().toMap()["caption"] == "first");
    const auto styled = gallery["formatted"].toString();
    CHECK(styled.contains("<b>Hi</b>") && styled.contains("https://www.reddit.com/r/test/"));
    CHECK(!styled.contains("file:") && conversation.rows.last().toMap()["formatted"] == "Reply");
    auto listing = parseRedlib(R"(
      <div class="post stickied" id="abc">
      <a class="post_author " href="/u/amy">u/amy</a>
      <h2 class="post_title"><a href="/r/test/search">News</a>
      <a href="/r/test/comments/abc/title/">Test &amp; title</a></h2></div>
      <a href="?sort=hot&amp;after=t3_abc">NEXT</a>)", false);
    CHECK(listing.valid && listing.rows.size() == 1 && listing.next == "t3_abc");
    CHECK(listing.rows.first().toMap()["title"] == "Test & title");
    CHECK(listing.rows.first().toMap()["path"] == "/r/test/comments/abc/");
    auto replies = parseRedlib(R"(
      <meta property="og:url" content="/r/test/comments/abc/title/">
      <h1 class="post_title"><a class="post_flair">News</a>Title</h1>
      <a id="post_url" href="file:///etc/passwd">unsafe</a>
      <div class="post_body"><div class="md">Hello</div></div>
      <div class="post_score"></div>
      <div id="a" class="comment"><a class="comment_author ">u/amy</a>
      <div class="comment_body "><div class="md">First</div></div><blockquote class="replies">
      <div id="b" class="comment"><a class="comment_author ">u/bob</a>
      <div class="comment_body ">Second</div><blockquote class="replies">)", true);
    CHECK(replies.valid && replies.rows.size() == 3);
    CHECK(replies.rows.first().toMap()["title"] == "Title");
    CHECK(replies.rows.first().toMap()["body"] == "Hello");
    CHECK(replies.rows.first().toMap()["url"].toString().isEmpty());
    CHECK(replies.rows.last().toMap()["author"] == "u/bob");
    CHECK(replies.rows.last().toMap()["body"] == "Second");
    qInfo() << "Parser tests passed";
    if (argc > 1) {
        QFile input(argv[1]);
        CHECK(input.open(QIODevice::ReadOnly));
        auto result = parsePage(input.readAll(), argc > 2);
        qInfo() << "Readable:" << result.valid << "rows:" << result.rows.size();
        return result.valid ? 0 : 1;
    }
}
