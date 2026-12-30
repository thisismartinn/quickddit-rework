#include "reader.h"
#include <QNetworkReply>
#include <QSettings>
#include <QTimer>
#include <QDir>
#include <QFile>
#include <QRegularExpression>

Reader::Reader(QObject *parent) : QObject(parent) {}

QString Reader::lastCommunity() const
{
    return QSettings().value("community", "technology").toString();
}

void Reader::cancel()
{
    if (!reply) return;
    auto pending = reply;
    reply = nullptr;
    pending->abort();
    emit changed();
}

void Reader::load(QString path, bool append)
{
    static const QRegularExpression valid("^/r/[a-zA-Z0-9_]{1,32}/(new/|top/|comments/[a-zA-Z0-9]+/)?$");
    if (!valid.match(path).hasMatch()) return;
    cancel();
    if (current != path) page = {};
    current = path;
    cursor = append ? page.next : QString();
    if (!path.contains("/comments/"))
        QSettings().setValue("community", path.section('/', 2, 2));
    error.clear();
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
    fetch(0);
    emit changed();
}

void Reader::fetch(int source)
{
    QUrl url(source == 1 ? "https://old.reddit.com" : "https://www.reddit.com");
    url.setPath(current + (source == 2 ? ".rss" : ""));
    if (!cursor.isEmpty()) url.setQuery("after=" + cursor);
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::SameOriginRedirectPolicy);
    request.setRawHeader("User-Agent", "Quickddit/2.0 (MeeGo Harmattan)");
    auto r = reply = network.get(request);
    QTimer::singleShot(25000, r, [r] { if (r->isRunning()) r->abort(); });
    connect(r, &QIODevice::readyRead, r, [r] {
        if (r->bytesAvailable() > 5 * 1024 * 1024) r->abort();
    });
    connect(r, &QNetworkReply::finished, this, [this, r, source] {
        r->deleteLater();
        if (r != reply) return;
        reply = nullptr;
        int status = r->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status == 429) {
            error = tr("Reddit is limiting requests. Try again later.");
        } else if (status == 403 || status == 401 || r->url().path().contains("/login")) {
            error = tr("Reddit denied anonymous access. Try another community or open Reddit in a browser.");
        } else if (r->error() != QNetworkReply::NoError && status != 404) {
            error = r->errorString();
        } else {
            auto result = status == 200 ? parsePage(r->readAll(), current.contains("/comments/")) : PageData{};
            if (!result.valid && source < 2) {
                fetch(source + 1);
                return;
            }
            if (!result.valid) {
                error = tr("No readable public page. Check the community name or try later.");
            } else if (cursor.isEmpty()) {
                page = result;
            } else {
                page.rows += result.rows;
                page.next = result.next == cursor ? QString() : result.next;
            }
        }
        emit changed();
    });
}
