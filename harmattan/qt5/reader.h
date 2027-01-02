#pragma once
#include <QNetworkAccessManager>
#include <QVariantList>
#include <QUrl>
#include <QLocalSocket>

class OAuth;

struct PageData {
    QVariantList rows;
    QString next;
    bool valid = false;
};
PageData parsePage(const QByteArray &bytes, bool discussion);
PageData parseRedlib(const QByteArray &bytes, bool discussion);
PageData parseReddit(const QByteArray &bytes, bool discussion);

class Reader : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList rows READ rows NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
    Q_PROPERTY(bool api MEMBER api)
    Q_PROPERTY(bool offline MEMBER offline)
    Q_PROPERTY(bool redlib MEMBER redlib)
    Q_PROPERTY(bool desktop MEMBER desktop)
    Q_PROPERTY(bool collapseReplies READ collapseReplies WRITE setCollapseReplies NOTIFY collapseChanged)
    Q_PROPERTY(bool more READ more NOTIFY changed)
public:
    explicit Reader(QObject *parent = nullptr, QNetworkAccessManager *transport = nullptr);
    bool collapseReplies() const;
    void setCollapseReplies(bool collapse);
    Q_INVOKABLE QString threadLink() const;
    Q_INVOKABLE void copyThread();
    Q_INVOKABLE void shareThread();
    void setOAuth(OAuth *session);
    QVariantList rows() const { return page.rows; }
    bool busy() const { return waiting || reply || socket; }
    QString message() const { return error; }
    bool more() const { return !page.next.isEmpty(); }
    Q_INVOKABLE void load(QString path, bool append = false);
    Q_INVOKABLE void search(QString community, QString text);
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void clear();
    Q_INVOKABLE QString lastCommunity() const;
    Q_INVOKABLE QString startupSource(bool configured) const;
    Q_INVOKABLE void rememberSource(QString name);
    Q_INVOKABLE bool useRedlibOnStart() const;
    Q_INVOKABLE void rememberRedlib(bool enabled);
signals:
    void collapseChanged();
    void linkNotice(QString text);
    void changed();
private:
    enum Source { Public, Old, Atom, Redlib, RedditApi };
    void fetch(int source);
    OAuth *oauth = nullptr;
    bool api = false;
    bool waiting = false;
    bool retried = false;
    void fetchDesktop();
    void finishDesktop(QString reason);
    QLocalSocket *socket = nullptr;
    bool desktop = false;
    bool lastDesktop = false;
    QNetworkAccessManager *network;
    QNetworkReply *reply = nullptr;
    bool offline = false;
    bool redlib = false;
    QString current, error, cursor, searchText;
    PageData page;
};
