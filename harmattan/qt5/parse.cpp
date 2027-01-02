#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>
#include <QDateTime>
#include "reader.h"
#include "linkobject.h"
#include <QRegularExpression>
#include <QTextDocumentFragment>
#include <QTextDocument>
#include <QTextBlock>
#include <QTextList>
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
        const int before = page.rows.size();
        add(page, item, comment);
        if (!comment && page.rows.size() > before) {
            auto row = page.rows.last().toMap();
            bool ok;
            const int score = attr(tag, legacy ? "data-score" : "score").toInt(&ok);
            if (ok && !tag.contains("score-hidden")) row["score"] = score;
            const int count = attr(tag, legacy ? "data-comments-count" : "comment-count").toInt(&ok);
            if (ok && count >= 0) row["commentsCount"] = count;
            page.rows.last() = row;
        }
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


namespace {
QString age(qint64 timestamp)
{
    qint64 seconds = qMax<qint64>(0, QDateTime::currentSecsSinceEpoch() - timestamp);
    if (seconds < 60) return QObject::tr("just now");
    if (seconds < 3600) return QObject::tr("%1m ago").arg(seconds / 60);
    if (seconds < 86400) return QObject::tr("%1h ago").arg(seconds / 3600);
    return QObject::tr("%1d ago").arg(seconds / 86400);
}

// Restrict automatic downloads to Reddit image hosts. The signed preview
// query must survive decoding JSON, including older &amp; separators.
QString mediaUrl(QString text)
{
    const QUrl u(text.replace("&amp;", "&"), QUrl::StrictMode);
    const auto host = u.host();
    if (!u.isValid() || u.scheme() != "https" || u.port(-1) != -1 || !u.userInfo().isEmpty()
        || !(host == "i.redd.it" || host == "preview.redd.it" || host == "external-preview.redd.it"
             || host.endsWith(".thumbs.redditmedia.com"))) return {};
    return u.toString(QUrl::FullyEncoded);
}

QString preview(const QJsonArray &sizes, const QJsonObject &source, int target)
{
    int best = 0;
    QString selected;
    auto consider = [&](const QJsonObject &image) {
        const int width = image["width"].toInt(image["x"].toInt());
        const auto link = mediaUrl(image["url"].toString(image["u"].toString()));
        if (link.isEmpty()) return;
        if (selected.isEmpty() || (best < target && width > best)
            || (width >= target && width < best)) {
            selected = link;
            best = width;
        }
    };
    for (const auto &size : sizes) consider(size.toObject());
    consider(source);
    return selected;
}

QVariantList photos(const QJsonObject &data)
{
    QVariantList result;
    const auto gallery = data["gallery_data"].toObject()["items"].toArray();
    const auto metadata = data["media_metadata"].toObject();
    for (const auto &value : gallery) {
        const auto item = value.toObject();
        const auto image = metadata[item["media_id"].toString()].toObject();
        if (image["e"] != "Image") continue;
        const auto source = image["s"].toObject();
        const auto url = preview(image["p"].toArray(), source, 480);
        const auto large = preview(image["p"].toArray(), source, 1080);
        if (!url.isEmpty()) result.append(QVariantMap{{"src", url}, {"large", large}, {"caption", item["caption"].toString()}});
        if (result.size() >= 20) break;
    }
    if (!result.isEmpty() || data["is_video"].toBool()) return result;
    const auto images = data["preview"].toObject()["images"].toArray();
    const auto image = images.isEmpty() ? QJsonObject() : images.first().toObject();
    auto url = preview(image["resolutions"].toArray(), image["source"].toObject(), 480);
    if (url.isEmpty()) {
        const auto direct = mediaUrl(data["url_overridden_by_dest"].toString(data["url"].toString()));
        if (QUrl(direct).host() == "i.redd.it") url = direct;
    }
    const auto large = preview(image["resolutions"].toArray(), image["source"].toObject(), 1080);
    if (!url.isEmpty()) result.append(QVariantMap{{"src", url}, {"large", large.isEmpty() ? url : large}, {"caption", ""}});
    return result;
}

// Qt Quick's styled text accepts a small set of tags. Emit only those we
// construct here, never remote HTML or user-supplied image tags.
QString styledBody(const QString &body)
{
    if (body.isEmpty() || body.size() > 50000) return {};
    QTextDocument doc;
    doc.setMarkdown(body, QTextDocument::MarkdownFeatures(QTextDocument::MarkdownDialectGitHub) | QTextDocument::MarkdownNoHTML);
    QString out;
    for (auto block = doc.begin(); block.isValid(); block = block.next()) {
        const auto format = block.blockFormat();
        const bool code = format.hasProperty(QTextFormat::BlockCodeLanguage)
            || format.hasProperty(QTextFormat::BlockCodeFence);
        if (!out.isEmpty()) out += block.textList() || code ? "<br>" : "<br><br>";
        if (format.intProperty(QTextFormat::BlockQuoteLevel)) out += "┃ ";
        if (auto list = block.textList()) {
            out += list->format().style() == QTextListFormat::ListDecimal
                ? list->itemText(block).toHtmlEscaped() + " " : QString("• ");
        }
        for (auto it = block.begin(); !it.atEnd(); ++it) {
            const auto part = it.fragment();
            const auto f = part.charFormat();
            QString text = f.isImageFormat() ? QObject::tr("[image]") : part.text().toHtmlEscaped();
            text.replace(QChar::LineSeparator, "<br>");
            if (code || f.fontFixedPitch()) {
                text.replace(' ', QChar::Nbsp);
                text = "<font color=\"#a5d8ff\">" + text + "</font>";
            }
            if (f.fontWeight() >= QFont::Bold || format.headingLevel()) text = "<b>" + text + "</b>";
            if (f.fontItalic()) text = "<i>" + text + "</i>";
            if (f.fontStrikeOut()) text = "<s>" + text + "</s>";
            const auto href = f.anchorHref();
            QUrl link(href, QUrl::StrictMode);
            if (href.startsWith('/') && !href.startsWith("//"))
                link = QUrl("https://www.reddit.com").resolved(link);
            if (link.isValid() && link.scheme() == "https" && !link.host().isEmpty() && link.userInfo().isEmpty())
                text = "<a href=\"" + link.toString(QUrl::FullyEncoded).toHtmlEscaped() + "\">" + text + "</a>";
            out += text;
        }
    }
    return out;
}

void unpack(PageData &page, const QJsonArray &children, bool comments, bool discussion, QVariantList parents = {})
{
    const int depth = parents.size();
    if (depth > 20) return;
    for (const auto &child : children) {
        if (page.rows.size() >= 300) break;
        const auto object = child.toObject();
        if (object["kind"].toString() != (comments ? "t1" : "t3")) continue;
        const auto data = object["data"].toObject();
        const auto path = discussionPath(data["permalink"].toString());
        if (!comments && (path.isEmpty() || data["title"].toString().isEmpty())) continue;
        const QUrl url(data["url"].toString());
        const bool concealed = data["over_18"].toBool() || data["spoiler"].toBool();
        const auto body = data[comments ? "body" : "selftext"].toString();
        const auto pictures = comments ? QVariantList{} : photos(data);
        auto thumb = concealed ? QString() : mediaUrl(data["thumbnail"].toString());
        if (!concealed && thumb.isEmpty() && !pictures.isEmpty()) {
            const auto previews = data["preview"].toObject()["images"].toArray();
            if (!previews.isEmpty()) thumb = preview(previews.first().toObject()["resolutions"].toArray(), {}, 96);
        }
        QVariantMap row{
            {"path", path}, {"id", data["name"].toString()},
            {"title", data["title"].toString()}, {"author", data["author"].toString()},
            {"body", body}, {"formatted", discussion ? styledBody(body) : QString()},
            {"photos", pictures}, {"concealed", concealed}, {"spoiler", data["spoiler"].toBool()},
            {"subreddit", data["subreddit"].toString()}, {"depth", qMin(9, depth)},
            {"created", age(qint64(data["created_utc"].toDouble()))},
            {"score", data["score"].toInt()}, {"commentsCount", data["num_comments"].toInt(-1)},
            {"domain", data["domain"].toString()}, {"isSelfPost", data["is_self"].toBool()},
            {"isScoreHidden", !data["score"].isDouble() || data["score_hidden"].toBool() || data["hide_score"].toBool()}, {"saved", data["saved"].toBool()},
            {"likes", data["likes"].isBool() ? (data["likes"].toBool() ? 1 : -1) : 0},
            {"isSticky", data["stickied"].toBool()}, {"isNSFW", data["over_18"].toBool()},
            {"isArchived", data["archived"].toBool()}, {"flairText", data["link_flair_text"].toString()},
            {"gilded", data["gilded"].toInt()}, {"thumbnailUrl", thumb},
            {"url", url.scheme() == "https" && !url.host().isEmpty() ? url.toString() : QString()}
        };
        page.rows.append(row);
        if (comments) {
            const int index = page.rows.size() - 1;
            QVariantList ancestors = parents;
            ancestors.append(index);
            unpack(page, data["replies"].toObject()["data"].toObject()["children"].toArray(), true, true, ancestors);
            row["parents"] = parents;
            row["replyCount"] = page.rows.size() - index - 1;
            page.rows[index] = row;
        }
    }
}
}

PageData parseReddit(const QByteArray &bytes, bool discussion)
{
    const auto doc = QJsonDocument::fromJson(bytes);
    const auto parts = doc.array();
    if (discussion && parts.size() < 2) return {};
    const auto root = discussion ? parts.first().toObject() : doc.object();
    const auto listing = root["data"].toObject();
    if (root["kind"] != "Listing" || !listing["children"].isArray()) return {};
    PageData result;
    unpack(result, listing["children"].toArray(), false, discussion);
    if (discussion) {
        if (result.rows.isEmpty()) return {};
        const auto replies = parts[1].toObject()["data"].toObject()["children"];
        if (!replies.isArray()) return {};
        unpack(result, replies.toArray(), true, true);
    } else {
        const auto next = listing["after"].toString();
        if (QRegularExpression("^t3_[A-Za-z0-9]+$").match(next).hasMatch()) result.next = next;
    }
    result.valid = true;
    return result;
}
