#pragma once
#include <QNetworkAccessManager>
#include <QVariantList>
#include <QUrl>
#include <QLocalSocket>

struct PageData {
    QVariantList rows;
    QString next;
    bool valid = false;
};
PageData parsePage(const QByteArray &bytes, bool discussion);
PageData parseRedlib(const QByteArray &bytes, bool discussion);

class Reader : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList rows READ rows NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
    Q_PROPERTY(bool offline MEMBER offline)
    Q_PROPERTY(bool redlib MEMBER redlib)
    Q_PROPERTY(bool desktop MEMBER desktop)
    Q_PROPERTY(bool more READ more NOTIFY changed)
public:
    explicit Reader(QObject *parent = nullptr);
    QVariantList rows() const { return page.rows; }
    bool busy() const { return reply || socket; }
    QString message() const { return error; }
    bool more() const { return !page.next.isEmpty(); }
    Q_INVOKABLE void load(QString path, bool append = false);
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void clear();
    Q_INVOKABLE QString lastCommunity() const;
    Q_INVOKABLE bool useRedlibOnStart() const;
    Q_INVOKABLE void rememberRedlib(bool enabled);
signals:
    void changed();
private:
    void fetch(int source);
    void fetchDesktop();
    void finishDesktop(QString reason);
    QLocalSocket *socket = nullptr;
    bool desktop = false;
    bool lastDesktop = false;
    QNetworkAccessManager network;
    QNetworkReply *reply = nullptr;
    bool offline = false;
    bool redlib = false;
    QString current, error, cursor;
    PageData page;
};
