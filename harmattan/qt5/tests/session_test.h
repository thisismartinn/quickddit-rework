#pragma once
#include "oauth_test.h"
#include <QElapsedTimer>
#include <QFile>

// Simulate the helper protocol without touching signond or using real credentials.
class SessionOAuth : public OAuth {
public:
    using OAuth::OAuth;
    int failure = 0;
    int calls = 0;
    void startKeyring(QProcess *helper) override {
        ++calls;
        helper->start("/bin/sh", {"-c", R"(
            read op id client secret
            [ "$client" = sample_id ] || exit 1
            [ "$1" = 0 ] || exit "$1"
            case "$op:$id:$secret" in
                save:0:ZXhhbXBsZS1yZWZyZXNo) printf 47 ;;
                load:47:) printf ZXhhbXBsZS1yZWZyZXNo ;;
                remove:47:) printf ok ;;
                *) exit 1 ;;
            esac
        )", "mock", QString::number(failure)});
    }
};

inline int sessionTest(QString step)
{
    FakeReddit fake;
    SessionOAuth auth(nullptr, &fake);
    auto wait = [&] {
        QElapsedTimer timer;
        timer.start();
        while (auth.busy() && timer.elapsed() < 5000)
            QCoreApplication::processEvents(QEventLoop::WaitForMoreEvents, 20);
        QCoreApplication::processEvents();
        return !auth.busy();
    };
    int authorized = 0, finished = 0;
    QObject::connect(&auth, &OAuth::authorized, [&]{ ++authorized; });
    QObject::connect(&auth, &OAuth::ready, [&](QString error){
        if (!error.isEmpty() && !step.startsWith("login-")) qFatal("Unexpected session error");
        ++finished;
    });
    if (step.startsWith("login-")) {
        fake.grants = 2;
        fake.denyCode = step == "login-denied";
        fake.refusals = fake.denyCode ? 0 : step == "login-retry" ? 1 : 3;
        if (!auth.configure("sample_id", fake.expectedRedirect)) return oauthFailure(__LINE__);
        auth.begin();
        if (auth.loginUrl().isEmpty()) return oauthFailure(__LINE__);
        auth.complete(fake.expectedRedirect + "?code=example&state=" +
                      QUrlQuery(QUrl(auth.loginUrl())).queryItemValue("state"));
        if (!wait() || auth.checkingLogin() || auth.calls) return oauthFailure(__LINE__);
        if (fake.denyCode)
            return fake.loginAttempts == 1 && !auth.signedIn() ? 0 : oauthFailure(__LINE__);
        if (fake.loginAttempts != 2) return oauthFailure(__LINE__);
        if (step == "login-retry")
            return authorized == 1 && auth.signedIn() ? 0 : oauthFailure(__LINE__);
        return !auth.signedIn() && !authorized && auth.message().contains("www.reddit.com")
            && !auth.message().contains("example") ? 0 : oauthFailure(__LINE__);
    }
    if (step == "save") {
        fake.grants = 2;
        if (!auth.configure("sample_id", fake.expectedRedirect)) return oauthFailure(__LINE__);
        auth.begin();
        if (auth.loginUrl().isEmpty()) return oauthFailure(__LINE__);
        auth.complete(fake.expectedRedirect + "?code=example&state=" +
                      QUrlQuery(QUrl(auth.loginUrl())).queryItemValue("state"));
        if (!wait() || !auth.signedIn() || auth.saved()) return oauthFailure(__LINE__);
        auth.saveLogin();
        if (!wait() || !auth.saved() || auth.calls != 2 ||
            !auth.storageMessage().contains("verified")) return oauthFailure(__LINE__);
        QSettings settings;
        settings.sync();
        QFile file(settings.fileName());
        if (!file.open(QIODevice::ReadOnly)) return oauthFailure(__LINE__);
        auto bytes = file.readAll();
        if (bytes.contains("example-refresh") || bytes.contains("ZXhhbXBsZS1yZWZyZXNo"))
            return oauthFailure(__LINE__);
        return 0;
    }
    if (!auth.saved() || auth.signedIn() || auth.calls) return oauthFailure(__LINE__);
    if (step == "denied") auth.failure = 3;
    else if (step != "blocked") fake.grants = 3;
    fake.revoked = step == "revoked";
    auth.ensure();
    auth.ensure();
    if (auth.signedIn() || !wait() || authorized || finished != 1) return oauthFailure(__LINE__);
    if (step == "blocked") {
        if (auth.calls || auth.signedIn()) return oauthFailure(__LINE__);
        auth.signOut();
        return wait() && !auth.saved() ? 0 : oauthFailure(__LINE__);
    }
    if (step == "denied" || step == "revoked") {
        if (auth.signedIn() || auth.storageMessage().isEmpty() || !auth.saved()
            || auth.bearer() != "public" || auth.calls != 1) return oauthFailure(__LINE__);
        auth.failure = 0;
        fake.grants = 3;
        fake.revoked = false;
        auth.restoreLogin();
        if (!wait() || authorized != 1) return oauthFailure(__LINE__);
    }
    if (!auth.signedIn() || auth.username() != "N9_Reader" || auth.bearer() != "user")
        return oauthFailure(__LINE__);
    if (step == "delete-failure") {
        auth.failure = 3;
        auth.signOut();
        if (!wait() || auth.signedIn() || !auth.saved()) return oauthFailure(__LINE__);
    }
    return 0;
}
