#pragma once
#include "oauth.h"
#include <QNetworkReply>
#include <QUrlQuery>
#include <QEventLoop>
#include <QSettings>

class FakeReply : public QNetworkReply {
public:
    FakeReply(QNetworkRequest request, int status, QByteArray body, QObject *parent)
        : QNetworkReply(parent), bytes(body) {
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
    int grants = 0, requests = 0;
    QNetworkReply *createRequest(Operation op, const QNetworkRequest &req, QIODevice *body) override {
        if (req.attribute(QNetworkRequest::RedirectPolicyAttribute).toInt() != QNetworkRequest::ManualRedirectPolicy)
            qFatal("Unexpected redirect policy");
        if (op == PostOperation) {
            if (req.url() != QUrl("https://www.reddit.com/api/v1/access_token")
                || req.rawHeader("Authorization") != "Basic " + QByteArray("sample_id:").toBase64())
                qFatal("Unexpected token endpoint or authentication");
            QUrlQuery form(QString::fromUtf8(body->readAll()));
            QString grant = form.queryItemValue("grant_type", QUrl::FullyDecoded);
            ++grants;
            if (grants <= 2 && (grant != "https://oauth.reddit.com/grants/installed_client"
                || form.queryItemValue("device_id").size() != 32)) qFatal("Invalid app grant");
            if (grants == 3 && (grant != "authorization_code" || form.queryItemValue("code") != "example"))
                qFatal("Invalid authorization code");
            if (grants == 4 && (grant != "refresh_token" || form.queryItemValue("refresh_token") != "example-refresh"))
                qFatal("Invalid refresh grant");
            return new FakeReply(req, 200, grants == 3
                ? R"({"access_token":"user","refresh_token":"example-refresh","expires_in":3600})"
                : R"({"access_token":"public","expires_in":3600})", this);
        }
        if (op != GetOperation || req.url().host() != "oauth.reddit.com"
            || req.url().path() != "/r/test" || req.rawHeader("Authorization") != "Bearer public")
            qFatal("Invalid API request");
        if (++requests == 1) return new FakeReply(req, 401, "{}", this);
        return new FakeReply(req, 200, R"({"kind":"Listing","data":{"children":[{"kind":"t3",
            "data":{"title":"Hello","permalink":"/r/test/comments/abc/"}}]}})", this);
    }
};

inline int oauthTest()
{
    FakeReddit fake;
    OAuth auth(nullptr, &fake);
    Reader reader(nullptr, &fake);
    reader.setOAuth(&auth);
    reader.setProperty("api", true);
    if (auth.configure("bad id") || !auth.configure("sample_id")) return 1;
    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);
    QObject::connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);
    timeout.start(5000);
    QObject::connect(&reader, &Reader::changed, [&] { if (!reader.busy()) loop.quit(); });
    reader.load("/r/test/");
    loop.exec();
    if (reader.rows().size() != 1 || fake.grants != 2 || fake.requests != 2) return 1;
    auth.begin();
    auto state = QUrlQuery(QUrl(auth.loginUrl())).queryItemValue("state");
    if (state.isEmpty()) return 1;
    auth.complete("http://127.0.0.1:8765/?state=wrong&code=example");
    if (auth.busy() || auth.loginUrl().isEmpty()) return 1;
    QObject::connect(&auth, &OAuth::ready, &loop, &QEventLoop::quit);
    auth.complete("http://127.0.0.1:8765/?state=" + state + "&code=example");
    loop.exec();
    if (!auth.signedIn() || auth.bearer() != "user") return 1;
    auth.ensure(true);
    loop.exec();
    if (fake.grants != 4 || !timeout.isActive()) return 1;
    auth.forget();
    if (auth.signedIn() || !auth.bearer().isEmpty() || !auth.clientId().isEmpty()) return 1;
    qInfo() << "Installed app, 401 renewal, callback validation, user grant and refresh passed";
    return 0;
}
