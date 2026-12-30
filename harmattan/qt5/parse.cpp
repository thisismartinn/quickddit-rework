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
