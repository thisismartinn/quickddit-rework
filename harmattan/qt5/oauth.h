#pragma once
#include <QNetworkAccessManager>
#include <QTcpServer>
#include <QTimer>
#include <QSslSocket>
#include <QProcess>

class OAuth : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString clientId READ clientId NOTIFY changed)
    Q_PROPERTY(QString redirectUrl READ redirectUrl NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
    Q_PROPERTY(QString pairingCode READ pairingCode NOTIFY changed)
    Q_PROPERTY(bool wifiActive READ wifiActive NOTIFY changed)
    Q_PROPERTY(bool embedded READ embedded CONSTANT)
    Q_PROPERTY(QString loginUrl READ loginUrl NOTIFY changed)
    Q_PROPERTY(bool signedIn READ signedIn NOTIFY changed)
    Q_PROPERTY(QString username READ username NOTIFY changed)
    Q_PROPERTY(QString storageMessage READ storageMessage NOTIFY changed)
    Q_PROPERTY(bool saved READ saved NOTIFY changed)
    Q_PROPERTY(bool checkingLogin READ checkingLogin NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
public:
    explicit OAuth(QObject *parent = nullptr, QNetworkAccessManager *transport = nullptr);
    QString clientId() const { return id; }
    QString redirectUrl() const { return callback; }
    QString message() const { return status; }
    QString loginUrl() const { return authorization.toString(QUrl::FullyEncoded); }
    bool signedIn() const { return !refresh.isEmpty() && !token.isEmpty(); }
    QString username() const { return accountName; }
    bool checkingLogin() const { return checking; }
    bool busy() const { return pending || storing || wifi; }
    Q_INVOKABLE bool configure(QString value, QString redirect = {});
    QString storageMessage() const { return storageStatus; }
    bool saved() const;
    Q_INVOKABLE void saveLogin();
    Q_INVOKABLE void restoreLogin();
    QString pairingCode() const { return pairing; }
    bool wifiActive() const { return wifi != nullptr; }
    Q_INVOKABLE void beginWifi(QString address);
    Q_INVOKABLE void confirmWifi();
    Q_INVOKABLE void begin();
    bool embedded() const;
    Q_INVOKABLE QString loginQr() const;
    Q_INVOKABLE void copyLoginUrl() const;
    Q_INVOKABLE void openLogin();
    Q_INVOKABLE QString callbackIssue(QString redirect) const;
    Q_INVOKABLE void complete(QString redirect);
    Q_INVOKABLE void cancelLogin();
    Q_INVOKABLE void signOut();
    Q_INVOKABLE void forget();
    void ensure(bool renew = false);
    QByteArray bearer() const { return token; }
    static QNetworkRequest request(QUrl url);
signals:
    void changed();
    void ready(QString error);
    void authorized();
    void forgotten();
protected:
    virtual void startKeyring(QProcess *helper);
private:
    QString storageStatus;
    bool firstUse = true, automatic = false;
    bool restoringLogin = false, savedCurrent = false;
    void prepareLogin();
    QSslSocket *wifi = nullptr;
    QString pairing;
    bool checking = false;
    bool storing = false;
    void keyring(QByteArray action, bool removeSettings = false);
    void lookupUsername();
    QString accountName;
    QNetworkReply *profile = nullptr;
    void exchange(const QString &code = {}, bool restoring = false, bool retry = false);
    void finish(QString error);
    void clearTokens();
    void acceptCallback();
    QNetworkAccessManager *manager;
    QNetworkReply *pending = nullptr;
    QProcess *browser = nullptr;
    QTcpServer listener;
    QTimer deadline;
    QString callback, id, status, state, refresh;
    QByteArray token;
    QUrl authorization;
    qint64 expiry = 0;
};
