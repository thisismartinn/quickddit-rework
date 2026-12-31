#pragma once
#include <QNetworkAccessManager>
#include <QTcpServer>
#include <QTimer>

class OAuth : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString clientId READ clientId NOTIFY changed)
    Q_PROPERTY(QString redirectUrl READ redirectUrl NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
    Q_PROPERTY(QString loginUrl READ loginUrl NOTIFY changed)
    Q_PROPERTY(bool signedIn READ signedIn NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
public:
    explicit OAuth(QObject *parent = nullptr, QNetworkAccessManager *transport = nullptr);
    QString clientId() const { return id; }
    QString redirectUrl() const { return callback; }
    QString message() const { return status; }
    QString loginUrl() const { return authorization.toString(QUrl::FullyEncoded); }
    bool signedIn() const { return !refresh.isEmpty(); }
    bool busy() const { return pending; }
    Q_INVOKABLE bool configure(QString value, QString redirect = {});
    Q_INVOKABLE void begin();
    Q_INVOKABLE void complete(QString redirect);
    Q_INVOKABLE void cancelLogin();
    Q_INVOKABLE void forget();
    void ensure(bool renew = false);
    QByteArray bearer() const { return token; }
    static QNetworkRequest request(QUrl url);
signals:
    void changed();
    void ready(QString error);
    void authorized();
private:
    void exchange(const QString &code = {});
    void finish(QString error);
    void clearTokens();
    void acceptCallback();
    QNetworkAccessManager *manager;
    QNetworkReply *pending = nullptr;
    QTcpServer listener;
    QTimer deadline;
    QString callback, id, status, state, refresh;
    QByteArray token;
    QUrl authorization;
    qint64 expiry = 0;
};
