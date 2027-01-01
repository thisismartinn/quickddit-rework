// Qt 4 signond adapter. Only the opaque identity number goes into QSettings.
#include <QCoreApplication>
#include <QTimer>
#include <QFile>
#include <SignOn/Identity>
#include <SignOn/identityinfo.h>
#include <SignOn/AuthSession>
#include <SignOn/SessionData>
#include <SignOn/Error>
#include <sys/resource.h>
#include <stdio.h>

class Keyring : public QObject {
    Q_OBJECT
public:
    SignOn::Identity *identity;
    QString label, operation, secret;
    quint32 id;
public slots:
    void start() {
        identity = id ? SignOn::Identity::existingIdentity(id, this)
                      : SignOn::Identity::newIdentity(SignOn::IdentityInfo(), this);
        if (!identity) return fail();
        connect(identity, SIGNAL(error(const SignOn::Error &)), SLOT(problem(const SignOn::Error &)));
        connect(identity, SIGNAL(credentialsStored(quint32)), SLOT(stored(quint32)));
        connect(identity, SIGNAL(removed()), SLOT(removed()));
        connect(identity, SIGNAL(info(const SignOn::IdentityInfo &)), SLOT(check(const SignOn::IdentityInfo &)));
        if (id) identity->queryInfo();
        else if (operation == "save") save();
        else fail();
    }
    void save() {
        SignOn::IdentityInfo info;
        info.setCaption("Quickddit Reddit authorization");
        info.setUserName(label);
        info.setSecret(secret, true);
        info.setRealms(QStringList() << "oauth.reddit.com");
        info.setMethod("password", QStringList() << "password");
        identity->storeCredentials(info);
    }
    void problem(const SignOn::Error &err) {
        // Return only a category. Daemon messages may contain private details.
        switch (err.type()) {
        case SignOn::Error::IdentityNotFound: QCoreApplication::exit(2); break;
        case SignOn::Error::PermissionDenied: QCoreApplication::exit(3); break;
        case SignOn::Error::MethodNotKnown:
        case SignOn::Error::MethodNotAvailable:
        case SignOn::Error::MechanismNotAvailable: QCoreApplication::exit(4); break;
        default: fail();
        }
    }
    void fail() { QCoreApplication::exit(1); }
    void stored(quint32 id) { printf("%u", id); QCoreApplication::quit(); }
    void removed() { printf("ok"); QCoreApplication::quit(); }
    void check(const SignOn::IdentityInfo &info) {
        if (info.userName() != label || info.caption() != "Quickddit Reddit authorization")
            return fail();
        if (operation == "remove") return identity->remove();
        if (operation == "save") return save();
        if (operation != "load") return fail();
        SignOn::AuthSession *session = identity->createSession("password");
        if (!session) return fail();
        connect(session, SIGNAL(error(const SignOn::Error &)), SLOT(problem(const SignOn::Error &)));
        connect(session, SIGNAL(response(const SignOn::SessionData &)), SLOT(reply(const SignOn::SessionData &)));
        SignOn::SessionData data;
        data.setRealm("oauth.reddit.com");
        data.setUiPolicy(SignOn::NoUserInteractionPolicy);
        session->process(data, "password");
    }
    void reply(const SignOn::SessionData &data) {
        if (data.Secret().isEmpty()) return QCoreApplication::exit(5);
        fputs(data.Secret().toUtf8().toBase64().constData(), stdout);
        QCoreApplication::quit();
    }
};

int main(int argc, char **argv)
{
    const rlimit noCore = {0, 0};
    setrlimit(RLIMIT_CORE, &noCore);
    QCoreApplication app(argc, argv);
    QFile input;
    if (!input.open(stdin, QIODevice::ReadOnly)) return 1;
    QList<QByteArray> args = input.read(16384).split(' ');
    if (args.size() != 4 || args[2].isEmpty()) return 1;
    Keyring key;
    key.operation = QString::fromLatin1(args[0]);
    key.label = "Quickddit/" + QString::fromLatin1(args[2]);
    key.secret = QString::fromUtf8(QByteArray::fromBase64(args[3]));
    if (key.operation == "save" && key.secret.isEmpty()) return 1;
    QTimer::singleShot(12000, &key, SLOT(fail()));
    key.id = args[1].toUInt();
    QTimer::singleShot(0, &key, SLOT(start()));
    return app.exec();
}
#include "keyring.moc"
