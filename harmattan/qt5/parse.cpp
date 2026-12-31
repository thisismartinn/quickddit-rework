#include "reader.h"
#include "linkobject.h"
#include <QRegularExpression>
#include <QTextDocumentFragment>
#include <QXmlStreamReader>

namespace {
QString plain(const QString &html)
{
    return QTextDocumentFragment::fromHtml(html).toPlainText().trimmed();
}

QString attr(const QString &tag, const QString &key)
{
    QRegularExpression re("\\s" + key + "\\s*=\\s*([\"'])(.*?)\\1",
                          QRegularExpression::DotMatchesEverythingOption);
    return plain(re.match(tag).captured(2));
}

// Never fetch a host or query supplied by a document.
QString discussionPath(const QString &link)
{
    static const QRegularExpression path("^(/r/\\w+/comments/[a-zA-Z0-9]+)(?:/|$)");
    QString base = path.match(QUrl(link).path()).captured(1);
    return base.isEmpty() ? QString() : base + "/";
}

void add(PageData &page, const LinkObject &item, bool comment)
{
    if (comment ? item.text().isEmpty() : item.title().isEmpty() || item.permalink().isEmpty())
        return;
    QUrl url = item.url();
    page.rows.append(QVariantMap{
        {"title", item.title()}, {"author", item.author()}, {"body", item.text()},
        {"path", item.permalink()}, {"id", item.fullname()},
        {"url", url.scheme() == "https" && !url.host().isEmpty() ? url.toString() : QString()}
    });
}

PageData atom(const QByteArray &bytes, bool discussion)
{
    PageData page;
    QXmlStreamReader xml(bytes);
    if (!xml.readNextStartElement() || xml.name() != "feed")
        return page;
    bool hasEntry = false;
    while (xml.readNextStartElement()) {
        if (xml.name() != "entry") {
            xml.skipCurrentElement();
            continue;
        }
        hasEntry = true;
        LinkObject item;
        QString content;
        while (xml.readNextStartElement()) {
            const QString key = xml.name().toString();
            if (key == "link") {
                item.setPermalink(discussionPath(xml.attributes().value("href").toString()));
                xml.skipCurrentElement();
            } else if (key == "author") {
                while (xml.readNextStartElement()) {
                    if (xml.name() == "name")
                        item.setAuthor(xml.readElementText());
                    else
                        xml.skipCurrentElement();
                }
            } else if (key == "content" || key == "title" || key == "id") {
                QString value = xml.readElementText(QXmlStreamReader::IncludeChildElements);
                if (key == "title") item.setTitle(value);
                if (key == "content") content = value;
                if (key == "id") item.setFullname(value);
            } else {
                xml.skipCurrentElement();
            }
        }
        bool comment = item.fullname().startsWith("t1_");
        if (comment && !discussion) continue;
        if (comment) item.setTitle({});
        if (discussion) {
            static const QRegularExpression link("<a\\s+[^>]*>\\[link\\]</a>");
            item.setUrl(QUrl(attr(link.match(content).captured(), "href")));
            item.setText(plain(content.section("<!-- SC_ON -->", -1).section("<!-- SC_OFF -->", 0, 0)));
        }
        add(page, item, comment);
    }
    if (xml.hasError()) return {};
    page.valid = !hasEntry || !page.rows.isEmpty();
    return page;
}
}

PageData parsePage(const QByteArray &bytes, bool discussion)
{
    if (bytes.trimmed().startsWith("<?xml") || bytes.trimmed().startsWith("<feed"))
        return atom(bytes, discussion);

    const QString html = QString::fromUtf8(bytes);
    // Bound each extraction to one post or comment, including nested replies.
    static const QRegularExpression tags(
        R"re(<(?:div\b(?=[^>]*\sdata-fullname=["']t[13]_)|shreddit-(?:post|comment)(?=\s))[^>]*>)re");
    static const QRegularExpression title(
        R"re(<a\b[^>]*\sclass=["']title(?:\s[^"']*)?["'][^>]*>(.*?)</a>)re",
        QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression body(
        R"re(<div\b[^>]*(?:class=["']md["']|slot=["'](?:text-body|comment)["'])[^>]*>(.*?)</div>)re",
        QRegularExpression::DotMatchesEverythingOption);
    PageData page;
    auto matches = tags.globalMatch(html);
    while (matches.hasNext() && page.rows.size() < 200) {
        auto match = matches.next();
        QString tag = match.captured();
        bool legacy = tag.startsWith("<div");
        QString id = attr(tag, legacy ? "data-fullname" : "id");
        if (id.isEmpty()) id = attr(tag, "thingid");
        bool comment = id.startsWith("t1_") || tag.startsWith("<shreddit-comment ");
        if ((comment && !discussion) || attr(tag, "data-promoted") == "true")
            continue;
        int end = matches.hasNext() ? matches.peekNext().capturedStart() : html.size();
        QString block = html.mid(match.capturedEnd(), end - match.capturedEnd());
        LinkObject item;
        item.setFullname(id);
        item.setAuthor(attr(tag, legacy ? "data-author" : "author"));
        if (!comment) {
            item.setTitle(legacy ? plain(title.match(block).captured(1)) : attr(tag, "post-title"));
            item.setPermalink(discussionPath(attr(tag, legacy ? "data-permalink" : "permalink")));
            item.setUrl(QUrl(attr(tag, legacy ? "data-url" : "content-href")));
        }
        if (discussion) item.setText(plain(body.match(block).captured(1)));
        add(page, item, comment);
    }
    page.valid = !page.rows.isEmpty();
    if (!discussion && page.valid) {
        static const QRegularExpression next(R"re(\bafter=(t3_[a-zA-Z0-9]+)\b)re");
        page.next = next.match(html).captured(1);
    }
    return page;
}

// Redlib renders posts and comments as HTML. Keep only text and validated
// routes. Never load remote resources, forms or scripts from the document.
PageData parseRedlib(const QByteArray &bytes, bool discussion)
{
    const QString html = QString::fromUtf8(bytes);
    using Re = QRegularExpression;
    const auto multiline = Re::DotMatchesEverythingOption;
    static const Re author(R"re(<(?:a|span) class="(?:post|comment)_author\b[^"]*"[^>]*>([^<]*)<)re");
    static const Re next(R"re(<a\s+href="\?[^"]*\bafter=(t3_[a-zA-Z0-9]+)")re");
    static const Re heading(R"re(<h2 class="post_title"[^>]*>(.*?)</h2>)re", multiline);
    static const Re link(R"re(<a\s+href="(/r/\w+/comments/[a-zA-Z0-9]+/[^"]*)"[^>]*>(.*?)</a>)re", multiline);
    static const Re title(R"re(<h1 class="post_title"[^>]*>(.*?)</h1>)re", multiline);
    static const Re flair(R"re(<a\b[^>]*class="post_flair"[^>]*>.*?</a>)re", multiline);
    static const Re postUrl(R"re(<a id="post_url"\s+href="([^"]+)")re");
    static const Re path(R"re(<meta property="og:url"\s+content="([^"]+)")re");
    static const Re postBody(R"re(<div class="post_body">(.*?)</div>\s*<div class="post_score")re", multiline);
    static const Re comments(R"re(<div\s+id="([a-zA-Z0-9]+)" class="comment"[^>]*>)re");
    static const Re body(R"re(<div class="comment_body\b[^"]*">(.*?)</div>\s*<blockquote class="replies")re", multiline);
    PageData result;
    if (!discussion) {
        static const Re post(R"re(<div class="post(?: [^"]*)?"\s+id="([a-zA-Z0-9]+)")re");
        auto entries = post.globalMatch(html);
        while (entries.hasNext() && result.rows.size() < 100) {
            auto entry = entries.next();
            int end = entries.hasNext() ? entries.peekNext().capturedStart() : html.size();
            QString block = html.mid(entry.capturedEnd(), end - entry.capturedEnd());
            auto a = link.match(heading.match(block).captured(1));
            LinkObject item;
            item.setFullname("t3_" + entry.captured(1));
            item.setPermalink(discussionPath(a.captured(1)));
            item.setTitle(plain(a.captured(2)));
            item.setAuthor(plain(author.match(block).captured(1)));
            add(result, item, false);
        }
        result.next = next.match(html).captured(1);
        result.valid = !result.rows.isEmpty() || html.contains("<center>No posts were found.</center>");
        return result;
    }

    auto replies = comments.globalMatch(html);
    const QString header = replies.hasNext() ? html.left(replies.peekNext().capturedStart()) : html;
    LinkObject item;
    item.setPermalink(discussionPath(path.match(header).captured(1)));
    item.setFullname("t3_" + item.permalink().section('/', 4, 4));
    item.setTitle(plain(title.match(header).captured(1).remove(flair)));
    item.setAuthor(plain(author.match(header).captured(1)));
    item.setText(plain(postBody.match(header).captured(1)));
    item.setUrl(QUrl(plain(postUrl.match(header).captured(1))));
    add(result, item, false);
    if (result.rows.isEmpty()) return {};
    while (replies.hasNext() && result.rows.size() <= 200) {
        auto comment = replies.next();
        int end = replies.hasNext() ? replies.peekNext().capturedStart() : html.size();
        QString block = html.mid(comment.capturedEnd(), end - comment.capturedEnd());
        LinkObject reply;
        reply.setFullname("t1_" + comment.captured(1));
        reply.setAuthor(plain(author.match(block).captured(1)));
        reply.setText(plain(body.match(block).captured(1)));
        add(result, reply, true);
    }
    result.valid = true;
    return result;
}
