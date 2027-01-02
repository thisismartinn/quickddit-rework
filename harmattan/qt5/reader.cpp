#include "phoneenvironment.h"
#include <QGuiApplication>
#include <QClipboard>
#include "oauth.h"
#include <QUrlQuery>
#include <QSet>
#include "relay.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include "reader.h"
#include <QNetworkReply>
#include <QSettings>
#include <QTimer>
#include <QDir>
#include <QFile>
#include <QRegularExpression>

static const QString redlibOrigin = QStringLiteral("https://redlib.hbubli.cc");

bool Reader::collapseReplies() const
{
    return QSettings().value("comments/collapseReplies", true).toBool();
}

void Reader::setCollapseReplies(bool collapse)
{
    if (collapse == collapseReplies()) return;
    QSettings().setValue("comments/collapseReplies", collapse);
    emit collapseChanged();
}

QString Reader::threadLink() const
{
    static const QRegularExpression thread("^/r/[A-Za-z0-9_]{1,32}/comments/[a-zA-Z0-9]+/$");
    return thread.match(current).hasMatch() ? "https://www.reddit.com" + current : QString();
}

void Reader::copyThread()
{
    if (threadLink().isEmpty()) return;
    QGuiApplication::clipboard()->setText(threadLink());
    emit linkNotice(tr("Thread link copied"));
}

void Reader::shareThread()
{
    if (threadLink().isEmpty()) return;
    auto helper = new QProcess(this);
    helper->setProcessEnvironment(phoneEnvironment());
    helper->setStandardErrorFile(QProcess::nullDevice());
    auto done = [this, helper](bool ok) {
        helper->deleteLater();
        if (!ok) emit linkNotice(tr("Sharing unavailable. Choose Copy link."));
    };
    connect(helper, &QProcess::errorOccurred, this, [done](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) done(false);
    });
    connect(helper, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
            [done](int code, QProcess::ExitStatus how) { done(!code && how == QProcess::NormalExit); });
    QTimer::singleShot(8000, helper, &QProcess::kill);
    helper->start("/opt/quickddit/login/bin/quickddit-share", QStringList{threadLink()});
}

QString Reader::startupSource(bool configured) const
{
    const auto saved = QSettings().value("readingSource").toString();
    if (saved == "Saved" || saved == "Public") return saved;
    if (saved == "Redlib" && useRedlibOnStart()) return saved;
    if (configured) return "API";
    return useRedlibOnStart() ? "Redlib" : "Public";
}

void Reader::rememberSource(QString name)
{
    if (name == "Desktop") return; // The SSH companion is temporary.
    rememberRedlib(name == "Redlib");
    QSettings().setValue("readingSource", name);
}

bool Reader::useRedlibOnStart() const
{
    return QSettings().value("publicFrontend").toString() == redlibOrigin;
}

void Reader::rememberRedlib(bool enabled)
{
    QSettings().setValue("publicFrontend", enabled ? redlibOrigin : QString());
}

Reader::Reader(QObject *parent, QNetworkAccessManager *transport) : QObject(parent),
    network(transport ? transport : new QNetworkAccessManager(this)) {}

QString Reader::lastCommunity() const
{
    return QSettings().value("community", "technology").toString();
}

void Reader::setOAuth(OAuth *session)
{
    oauth = session;
    connect(session, &OAuth::ready, this, [this](QString reason) {
        if (!waiting) return;
        waiting = false;
        if (reason.isEmpty()) fetch(RedditApi);
        else error = reason;
        emit changed();
    });
}

void Reader::cancel()
{
    waiting = false;
    if (socket) {
        auto pending = socket;
        socket = nullptr;
        pending->abort();
        pending->deleteLater();
        emit changed();
    }
    if (!reply) return;
    auto pending = reply;
    reply = nullptr;
    pending->abort();
    emit changed();
}

void Reader::clear()
{
    cancel();
    page = {};
    current.clear();
    searchText.clear();
    cursor.clear();
    error.clear();
    emit changed();
}

void Reader::search(QString community, QString text)
{
    static const QRegularExpression valid("^[a-zA-Z0-9_]{0,32}$");
    if (!api || !valid.match(community).hasMatch() || text.trimmed().isEmpty()) return;
    clear();
    searchText = text.trimmed().left(256);
    load(community.isEmpty() ? "/" : "/r/" + community + "/");
}

void Reader::load(QString path, bool append)
{
    static const QRegularExpression valid("^/r/[a-zA-Z0-9_]{1,32}/(new/|top/|comments/[a-zA-Z0-9]+/)?$");
    if (!valid.match(path).hasMatch() && !(api && (path == "/" || path == "/new/" || path == "/top/"))) return;
    cancel();
    if (current != path || lastDesktop != desktop) page = {};
    lastDesktop = desktop;
    current = path;
    cursor = append ? page.next : QString();
    if (!api && !desktop && !offline && path.startsWith("/r/") && !path.contains("/comments/"))
        QSettings().setValue("community", path.section('/', 2, 2));
    error.clear();
    if (api) {
        if (!oauth) {
            error = tr("API session unavailable.");
            emit changed();
            return;
        }
        waiting = true;
        retried = false;
        emit changed();
        oauth->ensure();
        return;
    }
    if (desktop) {
        fetchDesktop();
        return;
    }
    if (offline) {
        const QString folder = QDir::homePath() + "/MyDocs/Quickddit/";
        const QString name = path.contains("/comments/")
            ? path.section('/', 4, 4) : path.section('/', 2, 2);
        QFile file(folder + name + ".html");
        page = {};
        if (file.open(QIODevice::ReadOnly) && file.size() <= 5 * 1024 * 1024)
            page = parsePage(file.readAll(), path.contains("/comments/"));
        page.next.clear();
        if (!page.valid)
            error = tr("Save a Reddit page under 5 MB to %1.").arg(file.fileName());
        emit changed();
        return;
    }
    fetch(redlib ? Redlib : Public);
    emit changed();
}

void Reader::fetch(int source)
{
    QUrl url(source == Old ? "https://old.reddit.com" : "https://www.reddit.com");
    if (source == RedditApi) {
        url = QUrl("https://oauth.reddit.com");
        url.setPath(current == "/" ? "/" : current.chopped(1));
        QUrlQuery query;
        if (!searchText.isEmpty()) {
            url.setPath(current + "search");
            query.addQueryItem("q", QUrl::toPercentEncoding(searchText));
            query.addQueryItem("type", "link");
            query.addQueryItem("sort", "relevance");
            if (current != "/") query.addQueryItem("restrict_sr", "on");
        }
        query.addQueryItem("raw_json", "1");
        query.addQueryItem("limit", current.contains("/comments/") ? "100" : "25");
        if (!cursor.isEmpty()) query.addQueryItem("after", cursor);
        url.setQuery(query);
    } else if (source == Redlib) {
        url = QUrl(redlibOrigin);
        url.setPath(current.chopped(1));
    } else {
        url.setPath(current + (source == Atom ? ".rss" : ""));
    }
    if (source != RedditApi && !cursor.isEmpty()) url.setQuery("after=" + cursor);
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::SameOriginRedirectPolicy);
    if (source == Redlib) {
        request.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
        request.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
    }
    request.setRawHeader("User-Agent", "Quickddit/2.0 (MeeGo Harmattan)");
    if (source == RedditApi) {
        request = OAuth::request(url);
        request.setRawHeader("Authorization", "Bearer " + oauth->bearer());
    }
    auto r = reply = network->get(request);
    QTimer::singleShot(75000, r, [r] {
        if (r->isRunning()) {
            r->setProperty("timedOut", true);
            r->abort();
        }
    });
    connect(r, &QIODevice::readyRead, r, [r] {
        if (r->bytesAvailable() > 5 * 1024 * 1024) {
            r->setProperty("oversized", true);
            r->abort();
        }
    });
    connect(r, &QNetworkReply::finished, this, [this, r, source] {
        r->deleteLater();
        if (r != reply) return;
        reply = nullptr;
        int status = r->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (r->property("timedOut").toBool()) {
            error = tr("Request timed out after 75 seconds. Check your connection or change source.");
        } else if (r->property("oversized").toBool()) {
            error = tr("Page exceeds the 5 MiB phone limit.");
        } else if (source == RedditApi && status == 401 && !retried) {
            retried = true;
            waiting = true;
            oauth->ensure(true);
            return;
        } else if (source == RedditApi && status && status != 200 && status != 429) {
            error = tr("Reddit API returned HTTP %1. Check app permissions and community access.").arg(status);
        } else if (status == 429) {
            error = tr("Too many requests. Try again later.");
        } else if (status == 403 || status == 401 || r->url().path().contains("/login")) {
            error = source == Redlib ? tr("Redlib denied access. Try again later.")
                                : tr("Reddit denied public access. Choose a source in Settings.");
        } else if (r->error() != QNetworkReply::NoError && status != 404) {
            error = r->errorString();
        } else {
            PageData result;
            if (status == 200) {
                bool thread = current.contains("/comments/");
                const auto bytes = r->readAll();
                if (source == RedditApi) result = parseReddit(bytes, thread);
                else if (source == Redlib) result = parseRedlib(bytes, thread);
                else result = parsePage(bytes, thread);
            }
            if (!result.valid && source < Atom) {
                fetch(source + 1);
                return;
            }
            if (!result.valid) {
                error = source == RedditApi ? tr("Unexpected Reddit API response.")
                      : source == Redlib ? tr("Redlib returned no readable page. Check the name or try later.")
                                    : tr("No readable Reddit page. Choose a source in Settings.");
            } else if (cursor.isEmpty()) {
                page = result;
            } else {
                QSet<QString> known;
                for (const auto &row : page.rows)
                    known.insert(row.toMap().value("id").toString());
                const int oldSize = page.rows.size();
                for (const auto &row : result.rows) {
                    const QString id = row.toMap().value("id").toString();
                    if (id.isEmpty() || !known.contains(id)) page.rows.append(row);
                    known.insert(id);
                }
                page.next = result.next == cursor || oldSize == page.rows.size() ? QString() : result.next;
            }
        }
        emit changed();
    });
}

void Reader::fetchDesktop()
{
    auto client = socket = new QLocalSocket(this);
    emit changed();
    client->setReadBufferSize(5 * 1024 * 1024 + 2);
    connect(client, &QLocalSocket::connected, this, [this, client] {
        if (socket != client) return;
        QJsonObject req{{"path", current}, {"after", cursor}};
        client->write(QJsonDocument(req).toJson(QJsonDocument::Compact) + '\n');
    });
    connect(client, &QLocalSocket::readyRead, this, [this, client] {
        if (socket != client) return;
        if (client->canReadLine()) finishDesktop({});
    });
    connect(client, &QLocalSocket::errorOccurred, this, [this, client] {
        if (socket == client)
            finishDesktop(tr("Start the Quickddit desktop companion and sign in, then try again."));
    });
    QTimer::singleShot(60000, client, [this, client] {
        if (socket == client) finishDesktop(tr("Desktop request timed out. Try again."));
    });
    client->connectToServer(relayPath());
}

void Reader::finishDesktop(QString reason)
{
    auto client = socket;
    socket = nullptr;
    client->deleteLater();
    if (reason.isEmpty()) {
        auto obj = QJsonDocument::fromJson(client->readLine()).object();
        reason = obj.value("error").toString();
        if (reason.isEmpty() && !obj.value("rows").isArray())
            reason = tr("Invalid desktop response.");
        if (reason.isEmpty()) {
            QVariantList items;
            for (auto value : obj.value("rows").toArray()) {
                auto row = value.toObject().toVariantMap();
                QUrl link(row.value("url").toString());
                if (!link.isValid() || link.scheme() != "https" || link.host().isEmpty())
                    row["url"] = QString();
                items.append(row);
            }
            if (cursor.isEmpty()) page.rows.clear();
            page.rows += items;
            page.next = obj.value("next").toString();
            if (page.next == cursor || items.isEmpty()) page.next.clear();
        }
    }
    error = reason;
    emit changed();
}
