#include "oauth.h"
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QSettings>
#include <QTcpSocket>
#include <QUrlQuery>
#include <QUuid>

namespace {
const QString defaultCallback("http://127.0.0.1:8080/");

bool validCallback(const QString &value)
{
    static const QRegularExpression local(
        R"(^http://(?:127[.]0[.]0[.]1|localhost):[1-9][0-9]{3,4}(?:/[A-Za-z0-9._~/-]*)?$)");
    QUrl url(value, QUrl::StrictMode);
    return local.match(value).hasMatch() && url.isValid() && url.port() >= 1024
        && url.adjusted(QUrl::NormalizePathSegments) == url;
}

// Browsers add a root slash to a bare origin on the wire. Keep the
// registered string unchanged in both requests to Reddit.
QUrl wireUrl(QUrl url)
{
    if (url.path().isEmpty()) url.setPath("/");
    return url;
}
const QString grant("https://oauth.reddit.com/grants/installed_client");
}

OAuth::OAuth(QObject *parent, QNetworkAccessManager *transport) : QObject(parent),
    manager(transport ? transport : new QNetworkAccessManager(this))
{
    id = QSettings().value("reddit/clientId").toString();
    callback = QSettings().value("reddit/redirect",
        id.isEmpty() ? defaultCallback : QString("http://127.0.0.1:8765/")).toString();
    if (!validCallback(callback)) callback = defaultCallback;
    connect(&listener, &QTcpServer::newConnection, this, &OAuth::acceptCallback);
    deadline.setSingleShot(true);
    connect(&deadline, &QTimer::timeout, this, [this] {
        cancelLogin();
        finish(tr("Sign-in expired. Start again."));
    });
}

QNetworkRequest OAuth::request(QUrl url)
{
    QNetworkRequest req(url);
    req.setRawHeader("User-Agent", "meego:org.quickddit.reader:v2.0.0 (Nokia N9)");
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    req.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
    req.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
    req.setAttribute(QNetworkRequest::CacheSaveControlAttribute, false);
    return req;
}

void OAuth::clearTokens()
{
    if (pending) {
        auto old = pending;
        pending = nullptr;
        old->abort();
    }
    token.clear();
    refresh.clear();
    expiry = 0;
}

bool OAuth::configure(QString value, QString redirect)
{
    value = value.trimmed();
    if (!QRegularExpression("^[a-zA-Z0-9_-]{5,128}$").match(value).hasMatch()) {
        status = tr("Enter the client ID below the installed app name.");
        emit changed();
        return false;
    }
    redirect = redirect.trimmed();
    if (redirect.isEmpty()) redirect = callback;
    if (!validCallback(redirect)) {
        status = tr("Use http://127.0.0.1 or http://localhost with a port from 1024 to 65535 and an optional path.");
        emit changed();
        return false;
    }
    cancelLogin();
    callback = redirect;
    QSettings().setValue("reddit/redirect", callback);
    if (value != id) clearTokens();
    id = value;
    QSettings().setValue("reddit/clientId", id);
    status.clear();
    emit changed();
    return true;
}

void OAuth::forget()
{
    cancelLogin();
    clearTokens();
    id.clear();
    callback = defaultCallback;
    QSettings().remove("reddit/redirect");
    QSettings().remove("reddit/clientId");
    status.clear();
    emit changed();
}

void OAuth::cancelLogin()
{
    deadline.stop();
    listener.close();
    state.clear();
    authorization.clear();
    emit changed();
}

void OAuth::begin()
{
    if (id.isEmpty() || pending) return;
    cancelLogin();
    const int port = QUrl(callback).port();
    if (!listener.listen(QHostAddress::LocalHost, port)) {
        status = tr("Cannot listen on port %1. Check the port and try again.").arg(port);
        emit changed();
        return;
    }
    state = QUuid::createUuid().toString(QUuid::Id128);
    authorization = QUrl("https://www.reddit.com/api/v1/authorize.compact");
    QUrlQuery query;
    query.addQueryItem("client_id", id);
    query.addQueryItem("response_type", "code");
    query.addQueryItem("state", state);
    query.addQueryItem("redirect_uri", QUrl::toPercentEncoding(callback));
    query.addQueryItem("duration", "permanent");
    query.addQueryItem("scope", "read");
    authorization.setQuery(query);
    status = tr("Approve read access in the browser. Return here after approval.");
    deadline.start(600000);
    emit changed();
}

void OAuth::acceptCallback()
{
    while (auto *socket = listener.nextPendingConnection()) {
        socket->setReadBufferSize(8192);
        QTimer::singleShot(10000, socket, &QTcpSocket::abort);
        connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        connect(socket, &QTcpSocket::readyRead, this, [this, socket] {
            if (!socket->canReadLine() || socket->property("done").toBool()) return;
            socket->setProperty("done", true);
            const auto line = socket->readLine().split(' ');
            const auto path = wireUrl(QUrl(callback)).path().toUtf8();
            if (line.size() == 3 && line[0] == "GET" && line[1].startsWith(path + '?'))
                complete(callback + QString::fromLatin1(line[1].mid(path.size())));
            socket->write("HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nCache-Control: no-store\r\n"
                          "Referrer-Policy: no-referrer\r\nConnection: close\r\n\r\nReturn to Quickddit to check sign-in.");
            socket->disconnectFromHost();
        });
    }
}

void OAuth::complete(QString redirect)
{
    const QUrl url(redirect.trimmed(), QUrl::StrictMode);
    const QUrlQuery query(url);
    if (!url.isValid() || url.hasFragment() || wireUrl(url.adjusted(QUrl::RemoveQuery)) != wireUrl(QUrl(callback))
        || state.isEmpty() || query.allQueryItemValues("state") != QStringList{state}) {
        status = tr("The callback does not match this sign-in. Check the full URL.");
        emit changed();
        return;
    }
    cancelLogin();
    const auto code = query.queryItemValue("code", QUrl::FullyDecoded);
    if (query.hasQueryItem("error") || code.isEmpty() || query.allQueryItemValues("code").size() != 1) {
        finish(tr("Reddit sign-in was declined or incomplete."));
        return;
    }
    exchange(code);
}

void OAuth::ensure(bool renew)
{
    if (pending) return;
    if (id.isEmpty()) return finish(tr("Set your Reddit client ID first."));
    if (!renew && !token.isEmpty() && QDateTime::currentSecsSinceEpoch() < expiry)
        return emit ready({});
    exchange();
}

void OAuth::finish(QString error)
{
    status = error;
    emit changed();
    emit ready(error);
}

void OAuth::exchange(const QString &code)
{
    auto req = request(QUrl("https://www.reddit.com/api/v1/access_token"));
    req.setRawHeader("Authorization", "Basic " + (id.toUtf8() + ":").toBase64());
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    QByteArray data;
    if (!code.isEmpty()) {
        data = "grant_type=authorization_code&code=" + QUrl::toPercentEncoding(code)
             + "&redirect_uri=" + QUrl::toPercentEncoding(callback);
    } else if (!refresh.isEmpty()) {
        data = "grant_type=refresh_token&refresh_token=" + QUrl::toPercentEncoding(refresh);
    } else {
        QSettings settings;
        QString device = settings.value("reddit/device").toString();
        if (device.isEmpty()) {
            device = QUuid::createUuid().toString(QUuid::Id128);
            settings.setValue("reddit/device", device);
        }
        data = "grant_type=" + QUrl::toPercentEncoding(grant) + "&device_id=" + QUrl::toPercentEncoding(device);
    }
    auto r = pending = manager->post(req, data);
    status = tr("Connecting to Reddit");
    emit changed();
    QTimer::singleShot(60000, r, [r] { if (r->isRunning()) r->abort(); });
    connect(r, &QNetworkReply::finished, this, [this, r, login = !code.isEmpty()] {
        r->deleteLater();
        if (pending != r) return;
        pending = nullptr;
        int http = r->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (!http) return finish(r->error() == QNetworkReply::OperationCanceledError
                               ? tr("Reddit authorization timed out.") : r->errorString());
        if (http == 429) return finish(tr("Reddit rate limit. Try later."));
        if (http == 403) return finish(tr("Reddit denied API access. Check app approval and network access."));
        const auto json = QJsonDocument::fromJson(r->readAll()).object();
        const auto access = json["access_token"].toString().toLatin1();
        const auto updated = json["refresh_token"].toString();
        if (http != 200 || r->error() || access.isEmpty() || json.contains("error")
            || access.contains('\r') || access.contains('\n') || (login && updated.isEmpty()))
            return finish(tr("Reddit rejected authorization (HTTP %1). Check the installed app ID and redirect URI.").arg(http));
        token = access;
        expiry = QDateTime::currentSecsSinceEpoch() + qMax(0, json["expires_in"].toInt(3600) - 60);
        if (!updated.isEmpty()) refresh = updated;
        finish({});
        if (login) emit authorized();
    });
}
