#include "oauth.h"
#include <QNetworkProxy>
#include "qr/qrcodegen.hpp"
#include <QBuffer>
#include <QFileInfo>
#include <QGuiApplication>
#include <QClipboard>
#include <QImage>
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
// Browsers may hide the scheme, add an empty fragment or copy an
// HTML-escaped query. Use one parser for validation and redemption.
QUrl returnAddress(QString text)
{
    text = text.trimmed();
    if (text.startsWith("127.0.0.1:") || text.startsWith("localhost:"))
        text.prepend("http://");
    text.replace("&amp;", "&");
    QUrl url(text, QUrl::StrictMode);
    if (url.isValid() && url.hasFragment() &&
        (url.fragment().isEmpty() || url.fragment() == "_" || url.fragment() == "_=_"))
        url.setFragment(QString());
    return url;
}

QProcessEnvironment phoneEnvironment()
{
    auto env = QProcessEnvironment::systemEnvironment();
    // The private login window uses the device Qt 4 stack.
    for (const auto &key : env.keys()) {
        if (key.startsWith("QT_") || key.startsWith("QML") || key.startsWith("N9_")
            || key == "LD_LIBRARY_PATH" || key == "LD_PRELOAD" || key == "SSL_CERT_FILE"
            || key == "GIO_MODULE_DIR" || key == "FONTCONFIG_FILE")
            env.remove(key);
    }
    return env;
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
    checking = false;
    accountName.clear();
    if (profile) {
        auto old = profile;
        profile = nullptr;
        old->abort();
    }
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
    if (storing) return false;
    value = value.trimmed();
    if (value != id && (saved() || signedIn())) {
        status = tr("Sign out before changing the client ID.");
        emit changed();
        return false;
    }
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

bool OAuth::saved() const
{
    return QSettings().value("reddit/identity").toUInt() != 0;
}

void OAuth::saveLogin() { if (signedIn()) keyring("save"); }
void OAuth::restoreLogin() { if (saved() && !signedIn()) keyring("load"); }

void OAuth::keyring(QByteArray action, bool removeSettings)
{
    if (busy() || !state.isEmpty() || id.isEmpty()) return;
    auto helper = new QProcess(this);
    storing = true;
    status = tr("Contacting the phone credential store…");
    emit changed();
    helper->setProcessEnvironment(phoneEnvironment());
    helper->setStandardErrorFile(QProcess::nullDevice());
    const auto done = [this, helper, action, removeSettings](bool ok) {
        const auto result = helper->readAllStandardOutput();
        helper->deleteLater();
        storing = false;
        if (ok && action == "save" && result.toUInt()) {
            QSettings().setValue("reddit/identity", result.toUInt());
            status = tr("Sign-in saved on this phone.");
        } else if (ok && action == "remove" && result == "ok") {
            QSettings().remove("reddit/identity");
            if (removeSettings) forget();
            else signOut();
            return;
        } else if (ok && action == "load" && !result.isEmpty()) {
            refresh = QString::fromUtf8(QByteArray::fromBase64(result, QByteArray::AbortOnBase64DecodingErrors));
            if (!refresh.isEmpty()) {
                token.clear();
                exchange({}, true);
                return;
            }
            status = tr("The saved sign-in could not be read.");
        } else {
            status = action == "remove"
                ? tr("Could not delete the saved sign-in. Retry or revoke Quickddit on Reddit.")
                : tr("Phone credential store unavailable. You can still sign in for this session.");
        }
        emit changed();
    };
    connect(helper, &QProcess::errorOccurred, this, [done](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) done(false);
    });
    connect(helper, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
            [done](int code, QProcess::ExitStatus how) { done(!code && how == QProcess::NormalExit); });
    QTimer::singleShot(15000, helper, &QProcess::kill);
    helper->start("/opt/quickddit/login/bin/quickddit-keyring", QStringList{});
    helper->write(action + ' ' + QByteArray::number(QSettings().value("reddit/identity").toUInt())
                  + ' ' + id.toLatin1() + ' ' + (action == "save" ? refresh.toUtf8().toBase64() : QByteArray()));
    helper->closeWriteChannel();
}

void OAuth::signOut()
{
    if (storing) return;
    cancelLogin();
    clearTokens();
    if (saved()) return keyring("remove");
    status.clear();
    emit changed();
}

void OAuth::forget()
{
    if (storing) return;
    cancelLogin();
    if (saved()) {
        clearTokens();
        return keyring("remove", true);
    }
    clearTokens();
    id.clear();
    callback = defaultCallback;
    QSettings().remove("reddit/redirect");
    QSettings().remove("reddit/clientId");
    status.clear();
    emit forgotten();
    emit changed();
}

void OAuth::cancelLogin()
{
    if (wifi) {
        auto closing = wifi;
        wifi = nullptr;
        pairing.clear();
        closing->abort();
        closing->deleteLater();
        status.clear();
    }
    if (browser) {
        // Closing the control pipe also tears down the browser on parent exit.
        auto closing = browser;
        browser = nullptr;
        closing->closeWriteChannel();
        QTimer::singleShot(3000, closing, &QProcess::kill);
    }
    if (!authorization.isEmpty()) status.clear();
    deadline.stop();
    listener.close();
    state.clear();
    authorization.clear();
    emit changed();
}

void OAuth::begin()
{
    if (id.isEmpty() || busy()) return;
    cancelLogin();
    const int port = QUrl(callback).port();
    if (!listener.listen(QHostAddress::LocalHost, port)) {
        status = tr("Cannot listen on port %1. Check the port and try again.").arg(port);
        emit changed();
        return;
    }
    prepareLogin();
    emit changed();
}

void OAuth::prepareLogin()
{
    state = QUuid::createUuid().toString(QUuid::Id128);
    authorization = QUrl("https://www.reddit.com/api/v1/authorize");
    QUrlQuery query;
    query.addQueryItem("client_id", id);
    query.addQueryItem("response_type", "code");
    query.addQueryItem("state", state);
    query.addQueryItem("redirect_uri", QUrl::toPercentEncoding(callback));
    query.addQueryItem("duration", "permanent");
    query.addQueryItem("scope", "read identity");
    authorization.setQuery(query);
    status.clear();
    deadline.start(600000);
}

void OAuth::beginWifi(QString address)
{
    if (busy() || id.isEmpty()) return;
    cancelLogin();
    QHostAddress host(address.trimmed());
    if (host.protocol() != QAbstractSocket::IPv4Protocol ||
        !(host.isInSubnet(QHostAddress("10.0.0.0"), 8) ||
          host.isInSubnet(QHostAddress("172.16.0.0"), 12) ||
          host.isInSubnet(QHostAddress("192.168.0.0"), 16))) {
        status = tr("Enter the private IPv4 address shown by the Wi-Fi helper.");
        emit changed();
        return;
    }
    auto socket = wifi = new QSslSocket(this);
    socket->setProxy(QNetworkProxy::NoProxy);
    socket->setProtocol(QSsl::TlsV1_2OrLater);
    // Only this fresh LAN connection uses manual certificate authentication.
    // No OAuth data leaves the phone until the user compares the fingerprint.
    socket->setPeerVerifyMode(QSslSocket::QueryPeer);
    socket->setReadBufferSize(8192);
    const auto fail = [this, socket] {
        if (wifi != socket) return;
        cancelLogin();
        status = tr("Wi-Fi sign-in stopped. Restart the helper and check your network.");
        emit changed();
    };
    connect(socket, &QSslSocket::encrypted, this, [this, socket, fail] {
        if (wifi != socket) return;
        auto bytes = socket->peerCertificate().digest(QCryptographicHash::Sha256).toHex().left(20).toUpper();
        if (bytes.size() != 20) return fail();
        for (int i = 16; i > 0; i -= 4) bytes.insert(i, ' ');
        pairing = QString::fromLatin1(bytes);
        status = tr("Compare all five groups with the computer. If identical, type yes there and confirm here.");
        deadline.start(120000);
        emit changed();
    });
    connect(socket, &QSslSocket::readyRead, this, [this, socket, fail] {
        if (wifi != socket) return;
        if (state.isEmpty() || socket->bytesAvailable() >= 8192) return fail();
        if (!socket->canReadLine()) return;
        complete(QString::fromLatin1(socket->readLine()));
        if (wifi == socket) fail();
    });
    connect(socket, &QSslSocket::errorOccurred, this, fail);
    connect(socket, &QSslSocket::disconnected, this, fail);
    deadline.start(20000);
    status = tr("Connecting to the Wi-Fi helper…");
    emit changed();
    socket->connectToHostEncrypted(host.toString(), 38471);
}

void OAuth::confirmWifi()
{
    if (!wifi || !wifi->isEncrypted() || pairing.isEmpty() || !state.isEmpty()) return;
    pairing.clear();
    prepareLogin();
    status = tr("Approve access in your computer browser.");
    wifi->write(authorization.toEncoded() + '\n');
    emit changed();
}

bool OAuth::embedded() const
{
    return QFileInfo("/opt/quickddit/login/bin/quickddit-login").isExecutable();
}

void OAuth::copyLoginUrl() const
{
    if (!authorization.isEmpty()) QGuiApplication::clipboard()->setText(loginUrl());
}

QString OAuth::loginQr() const
{
    if (authorization.isEmpty()) return {};
    using qrcodegen::QrCode;
    try {
        const auto code = QrCode::encodeText(authorization.toEncoded().constData(), QrCode::Ecc::MEDIUM);
        const int size = code.getSize() + 8;
        const int zoom = qMax(1, 420 / size);
        QImage image(size, size, QImage::Format_RGB32);
        image.fill(Qt::white);
        for (int y = 0; y < size - 8; ++y)
            for (int x = 0; x < size - 8; ++x)
                if (code.getModule(x, y)) image.setPixel(x + 4, y + 4, qRgb(0, 0, 0));
        QBuffer png;
        if (!png.open(QIODevice::WriteOnly) || !image.scaled(size * zoom, size * zoom).save(&png, "PNG"))
            return {};
        return "data:image/png;base64," + QString::fromLatin1(png.data().toBase64());
    } catch (const std::length_error &) {
        return {};
    }
}

void OAuth::openLogin()
{
    if (browser || authorization.isEmpty() || pending) return;
    auto child = browser = new QProcess(this);
    auto env = phoneEnvironment();
    env.insert("N9_NO_JS", "0");
    env.insert("QUICKDDIT_CALLBACK", callback);
    child->setProcessEnvironment(env);
    child->setStandardErrorFile(QProcess::nullDevice());
    child->setStandardOutputFile(QProcess::nullDevice());
    const auto closed = [this, child](bool failed) {
        child->deleteLater();
        if (browser != child) return;
        browser = nullptr;
        cancelLogin();
        status = failed ? tr("Sign-in window unavailable. Try the system browser.")
                        : tr("Sign-in closed. You can retry or use the system browser.");
        emit changed();
    };
    connect(child, &QProcess::errorOccurred, this, [closed](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) closed(true);
    });
    connect(child, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
        [closed](int code, QProcess::ExitStatus how) { closed(code || how == QProcess::CrashExit); });
    child->start("/opt/quickddit/login/bin/quickddit-login", QStringList{});
    child->write(authorization.toEncoded() + '\n');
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

QString OAuth::callbackIssue(QString redirect) const
{
    if (state.isEmpty()) return tr("This sign-in has ended. Start again.");
    const QUrl url = returnAddress(redirect);
    if (!url.isValid() || url.hasFragment())
        return tr("Copy the full address from the browser.");
    if (url.host() == "www.reddit.com")
        return tr("Choose Allow first, then copy the new address.");
    if (wireUrl(url.adjusted(QUrl::RemoveQuery)) != wireUrl(QUrl(callback)))
        return tr("Wrong return address. Check %1.").arg(callback);
    const QUrlQuery query(url);
    if (!query.hasQueryItem("state"))
        return tr("Missing state. Copy the full address.");
    if (query.allQueryItemValues("state") != QStringList{state})
        return tr("Use the link from the current QR code.");
    if (query.hasQueryItem("error"))
        return tr("Reddit did not approve access. Cancel and start again.");
    if (query.allQueryItemValues("code").size() != 1 || query.queryItemValue("code").isEmpty())
        return tr("Missing or invalid code. Copy the address after Allow.");
    return {};
}

void OAuth::complete(QString redirect)
{
    if (checking) return;
    const QString issue = callbackIssue(redirect);
    const QUrlQuery query(returnAddress(redirect));
    if (!issue.isEmpty()) {
        status = issue;
        emit changed();
        return;
    }
    const auto code = query.queryItemValue("code", QUrl::FullyDecoded);
    cancelLogin();
    exchange(code);
}

void OAuth::ensure(bool renew)
{
    if (wifi) return emit ready(tr("Finish Wi-Fi sign-in first."));
    if (storing) return emit ready(tr("Wait for the credential store and try again."));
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

void OAuth::exchange(const QString &code, bool restoring)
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
    checking = !code.isEmpty() || restoring;
    status = checking ? tr("Checking your sign-in with Reddit…") : tr("Connecting to Reddit");
    emit changed();
    QTimer::singleShot(60000, r, [r] { if (r->isRunning()) r->abort(); });
    connect(r, &QNetworkReply::finished, this, [this, r, restoring, login = !code.isEmpty()] {
        r->deleteLater();
        if (pending != r) return;
        pending = nullptr;
        checking = false;
        const QString restored = restoring ? refresh : QString();
        if (restoring) refresh.clear();
        int http = r->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (!http) return finish(r->error() == QNetworkReply::OperationCanceledError
                               ? tr("Reddit authorization timed out.") : r->errorString());
        if (http == 429) return finish(tr("Reddit rate limit. Try later."));
        if (http == 403) return finish(tr("Reddit denied API access. Check app approval and network access."));
        const auto json = QJsonDocument::fromJson(r->readAll()).object();
        if (login && json["error"].toString() == "invalid_grant")
            return finish(tr("The approval link expired or was already used. Start a new sign-in."));
        const auto access = json["access_token"].toString().toLatin1();
        const auto updated = json["refresh_token"].toString();
        if (http != 200 || r->error() || access.isEmpty() || json.contains("error")
            || access.contains('\r') || access.contains('\n') || (login && updated.isEmpty()))
            return finish(tr("Reddit rejected authorization (HTTP %1). Check the installed app ID and redirect URI.").arg(http));
        token = access;
        expiry = QDateTime::currentSecsSinceEpoch() + qMax(0, json["expires_in"].toInt(3600) - 60);
        if (restoring) refresh = restored;
        if (!updated.isEmpty()) refresh = updated;
        if (login || restoring) {
            accountName.clear();
            // Previously saved read-only grants remain usable without reauthorization.
            if (!json.contains("scope") || json["scope"].toString().split(' ').contains("identity"))
                lookupUsername();
        }
        finish({});
        if (login || restoring) emit authorized();
    });
}

// Profile failure must never interrupt the feed or invalidate an existing grant.
void OAuth::lookupUsername()
{
    auto req = request(QUrl("https://oauth.reddit.com/api/v1/me"));
    req.setRawHeader("Authorization", "Bearer " + token);
    auto reply = profile = manager->get(req);
    QTimer::singleShot(15000, reply, [reply] { if (reply->isRunning()) reply->abort(); });
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        if (reply != profile) return;
        profile = nullptr;
        if (!signedIn() || reply->error() ||
            reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 200) return;
        const auto name = QJsonDocument::fromJson(reply->readAll()).object()["name"].toString();
        if (!QRegularExpression("^[A-Za-z0-9_-]{1,32}$").match(name).hasMatch()) return;
        accountName = name;
        emit changed();
    });
}
