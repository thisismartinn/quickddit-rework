#include <QCoreApplication>
#include <QImage>
#include <QTcpSocket>
#pragma once
#include "oauth.h"
#include <QNetworkReply>
#include <QUrlQuery>
#include <QEventLoop>
#include <QSettings>

class FakeReply : public QNetworkReply {
public:
    FakeReply(QNetworkRequest request, int status, QByteArray body, QObject *parent, NetworkError failure = NoError)
        : QNetworkReply(parent), bytes(body) {
        if (failure != NoError) setError(failure, "Simulated network failure");
        setUrl(request.url());
        setRequest(request);
        setAttribute(QNetworkRequest::HttpStatusCodeAttribute, status);
        open(ReadOnly | Unbuffered);
        QTimer::singleShot(0, this, [this] {
            setFinished(true);
            emit readyRead();
            emit finished();
        });
    }
    void abort() override {}
    qint64 bytesAvailable() const override { return bytes.size() + QNetworkReply::bytesAvailable(); }
    qint64 readData(char *out, qint64 max) override {
        if (bytes.isEmpty()) return -1;
        int count = qMin<qint64>(max, bytes.size());
        memcpy(out, bytes.constData(), count);
        bytes.remove(0, count);
        return count;
    }
private:
    QByteArray bytes;
};

class FakeReddit : public QNetworkAccessManager {
public:
    bool revoked = false;
    int refusals = 0, loginAttempts = 0;
    bool denyCode = false;
    int grants = 0, requests = 0;
    QString expectedRedirect = "http://localhost:8080/quickddit";
    QNetworkReply *createRequest(Operation op, const QNetworkRequest &req, QIODevice *body) override {
        if (req.attribute(QNetworkRequest::RedirectPolicyAttribute).toInt() != QNetworkRequest::ManualRedirectPolicy)
            qFatal("Unexpected redirect policy");
        if (op == PostOperation) {
            if (req.url() != QUrl("https://www.reddit.com/api/v1/access_token")
                || req.rawHeader("Authorization") != "Basic " + QByteArray("sample_id:").toBase64())
                qFatal("Unexpected token endpoint or authentication");
            QUrlQuery form(QString::fromUtf8(body->readAll()));
            QString grant = form.queryItemValue("grant_type", QUrl::FullyDecoded);
            if (grant == "authorization_code") {
                ++loginAttempts;
                if (loginAttempts <= refusals)
                    return new FakeReply(req, 0, {}, this, QNetworkReply::ConnectionRefusedError);
                if (denyCode) return new FakeReply(req, 400, R"({"error":"invalid_grant"})", this);
            }
            ++grants;
            if (grants <= 2 && (grant != "https://oauth.reddit.com/grants/installed_client"
                || form.queryItemValue("device_id").size() != 32)) qFatal("Invalid app grant");
            if (grants == 3 && (grant != "authorization_code" || form.queryItemValue("code") != "example"
                || form.queryItemValue("redirect_uri", QUrl::FullyDecoded) != expectedRedirect))
                qFatal("Invalid authorization code");
            if (grants == 4 && (grant != "refresh_token" || form.queryItemValue("refresh_token") != "example-refresh"))
                qFatal("Invalid refresh grant");
            if (grant == "refresh_token") {
                if (revoked) return new FakeReply(req, 400, R"({"error":"invalid_grant"})", this);
                return new FakeReply(req, 200, R"({"access_token":"user","expires_in":3600})", this);
            }
            return new FakeReply(req, 200, grants == 3
                ? R"({"scope":"identity read","access_token":"user","refresh_token":"example-refresh","expires_in":3600})"
                : R"({"access_token":"public","expires_in":3600})", this);
        }
        if (req.url() == QUrl("https://oauth.reddit.com/api/v1/me")) {
            if (op != GetOperation || req.rawHeader("Authorization") != "Bearer user")
                qFatal("Invalid profile request");
            return new FakeReply(req, 200, R"({"name":"N9_Reader"})", this);
        }
        if (op != GetOperation || req.url().host() != "oauth.reddit.com"
            || req.rawHeader("Authorization") != "Bearer public")
            qFatal("Invalid API request");
        if (req.url().path().endsWith("/search")) {
            QUrlQuery query(req.url());
            if (query.queryItemValue("q", QUrl::FullyDecoded) != "C++ & Qt" ||
                (req.url().path() == "/r/test/search" && query.queryItemValue("restrict_sr") != "on") ||
                (req.url().path() == "/search" && query.hasQueryItem("restrict_sr")))
                qFatal("Unexpected search query");
        } else if (req.url().path() != "/r/test") qFatal("Invalid listing path");
        if (++requests == 1) return new FakeReply(req, 401, "{}", this);
        return new FakeReply(req, 200, R"({"kind":"Listing","data":{"children":[{"kind":"t3",
            "data":{"title":"Hello","permalink":"/r/test/comments/abc/"}}]}})", this);
    }
};

inline int oauthFailure(int line)
{
    qWarning("OAuth test failed at line %d", line);
    return 1;
}

inline int oauthTest()
{
    FakeReddit fake;
    OAuth auth(nullptr, &fake);
    Reader reader(nullptr, &fake);
    if (reader.startupSource(false) != "Public" || reader.startupSource(true) != "API")
        return oauthFailure(__LINE__);
    for (QString source : {"Public", "Redlib", "Saved", "API"}) {
        reader.rememberSource(source);
        reader.rememberSource("Desktop");
        if (reader.startupSource(true) != source) return oauthFailure(__LINE__);
    }
    reader.setOAuth(&auth);
    reader.setProperty("api", true);
    if (auth.configure("bad id") || !auth.configure("sample_id")) return oauthFailure(__LINE__);
    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);
    QObject::connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);
    timeout.start(5000);
    QObject::connect(&reader, &Reader::changed, [&] { if (!reader.busy()) loop.quit(); });
    reader.load("/r/test/");
    loop.exec();
    if (reader.rows().size() != 1 || fake.grants != 2 || fake.requests != 2) return oauthFailure(__LINE__);
    reader.search("test", "C++ & Qt");
    loop.exec();
    reader.search("", "C++ & Qt");
    loop.exec();
    if (fake.requests != 4) return oauthFailure(__LINE__);
    for (QString bad : {"http://0.0.0.0:8080/", "http://localhost:70000/", "http://localhost:80/",
                        "http://localhost:8080/../bad", "https://example.org:8080/", "http://localhost:8080/?a=b"})
        if (auth.configure("sample_id", bad)) return oauthFailure(__LINE__);
    if (!auth.configure("sample_id", "http://127.0.0.1:8080")) return oauthFailure(__LINE__);
    auth.begin();
    const QUrl approval(auth.loginUrl());
    if (approval.adjusted(QUrl::RemoveQuery) != QUrl("https://www.reddit.com/api/v1/authorize")
        || QUrlQuery(approval).queryItemValue("client_id") != "sample_id"
        || QUrlQuery(approval).queryItemValue("scope", QUrl::FullyDecoded) != "read identity"
        || QUrlQuery(approval).queryItemValue("response_type") != "code")
        return oauthFailure(__LINE__);
    const auto png = QByteArray::fromBase64(auth.loginQr().section(',', 1).toLatin1());
    if (QImage::fromData(png).isNull()) return oauthFailure(__LINE__);
    if (QUrlQuery(QUrl(auth.loginUrl())).queryItemValue("redirect_uri", QUrl::FullyDecoded)
        != "http://127.0.0.1:8080") return oauthFailure(__LINE__);
    const QString attempt = QUrlQuery(approval).queryItemValue("state");
    const QString query = "?code=example&state=" + attempt;
    for (const QString &address : QStringList{
             auth.redirectUrl() + query, auth.redirectUrl() + "/" + query + "#",
             " 127.0.0.1:8080/" + query + "#_=_ ",
             auth.redirectUrl() + "/?code=example&amp;state=" + attempt})
        if (!auth.callbackIssue(address).isEmpty()) return oauthFailure(__LINE__);
    for (const QString &address : QStringList{
             "http://localhost:8080/" + query, "http://127.0.0.1:8081/" + query,
             "https://127.0.0.1:8080/" + query, auth.redirectUrl() + query + "#code=other",
             auth.redirectUrl() + query + "&code=other", auth.redirectUrl() + query + "&error=denied"})
        if (auth.callbackIssue(address).isEmpty()) return oauthFailure(__LINE__);
    auth.cancelLogin();
    if (!auth.loginQr().isEmpty()) return oauthFailure(__LINE__);
    if (!auth.configure("sample_id", "http://localhost:8080/quickddit")) return oauthFailure(__LINE__);
    if (OAuth().redirectUrl() != auth.redirectUrl()) return oauthFailure(__LINE__);
    auth.begin();
    auto state = QUrlQuery(QUrl(auth.loginUrl())).queryItemValue("state");
    if (state.isEmpty()) return oauthFailure(__LINE__);
    const auto callback = "http://localhost:8080/quickddit?state=" + state;
    if (!auth.callbackIssue(callback + "&code=example").isEmpty()
        || auth.callbackIssue(callback).isEmpty()
        || auth.callbackIssue(callback + "&code=a&code=b").isEmpty()
        || auth.callbackIssue(callback + "&code=a&state=bad").isEmpty())
        return oauthFailure(__LINE__);
    auth.complete("http://localhost:8080/quickddit?state=wrong&code=example");
    auth.complete("http://localhost:8080/other?state=" + state + "&code=example");
    auth.complete("http://localhost:8765/quickddit?state=" + state + "&code=example");
    if (auth.busy() || auth.loginUrl().isEmpty()) return oauthFailure(__LINE__);
    QObject::connect(&auth, &OAuth::ready, &loop, &QEventLoop::quit);
    QTcpSocket browser;
    browser.connectToHost(QHostAddress::LocalHost, 8080);
    if (!browser.waitForConnected(1000)) return oauthFailure(__LINE__);
    browser.write("GET /quickddit?state=" + state.toLatin1() + "&code=example HTTP/1.1\r\nHost: localhost:8080\r\n\r\n");
    loop.exec();
    if (!auth.signedIn() || auth.bearer() != "user") return oauthFailure(__LINE__);
    QCoreApplication::processEvents();
    if (auth.username() != "N9_Reader") return oauthFailure(__LINE__);
    auth.ensure(true);
    loop.exec();
    if (fake.grants != 4 || !timeout.isActive()) return oauthFailure(__LINE__);
    auth.signOut();
    if (auth.signedIn() || !auth.username().isEmpty() || !auth.bearer().isEmpty()
        || auth.clientId() != "sample_id" || auth.redirectUrl() != fake.expectedRedirect)
        return oauthFailure(__LINE__);
    auth.forget();
    if (auth.signedIn() || !auth.bearer().isEmpty() || !auth.clientId().isEmpty()) return oauthFailure(__LINE__);
    qInfo() << "Installed app, search, 401 renewal, port 8080 callback, user grant and refresh passed";
    return 0;
}

// Desktop integration test. Only the test binary confirms a known test certificate.
inline int wifiTest(QString address, QString port, QString fingerprint)
{
    FakeReddit fake;
    fake.grants = 2;
    fake.expectedRedirect = "http://localhost:" + port + "/quickddit";
    OAuth auth(nullptr, &fake);
    if (!auth.configure("sample_id", fake.expectedRedirect)) return oauthFailure(__LINE__);
    auth.beginWifi("203.0.113.1");
    if (auth.wifiActive()) return oauthFailure(__LINE__);
    QEventLoop loop;
    bool matched = false;
    QObject::connect(&auth, &OAuth::changed, [&] {
        if (!auth.pairingCode().isEmpty()) {
            if (!auth.loginUrl().isEmpty() || auth.pairingCode() != fingerprint) {
                auth.cancelLogin();
                loop.quit();
                return;
            }
            matched = true;
            auth.confirmWifi();
        }
    });
    QObject::connect(&auth, &OAuth::authorized, &loop, &QEventLoop::quit);
    QTimer::singleShot(8000, &loop, &QEventLoop::quit);
    auth.beginWifi(address);
    loop.exec();
    if (!matched || !auth.signedIn() || auth.wifiActive() || !auth.loginUrl().isEmpty()
        || fake.grants != 3) {
        qWarning() << auth.message();
        return oauthFailure(__LINE__);
    }
    return 0;
}
