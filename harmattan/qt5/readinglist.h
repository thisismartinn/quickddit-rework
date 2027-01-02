#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>

// Local to this phone. Never persist Reddit replies, preview URLs or grants.
class ReadingList : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList history READ history NOTIFY historyChanged)
    Q_PROPERTY(QVariantList bookmarks READ bookmarks NOTIFY bookmarksChanged)
    Q_PROPERTY(QVariantMap visited READ visited NOTIFY historyChanged)
    Q_PROPERTY(bool recording READ recording WRITE setRecording NOTIFY recordingChanged)
public:
    ReadingList();
    QVariantList history() const { return recent; }
    QVariantList bookmarks() const { return saved; }
    QVariantMap visited() const { return seen; }
    bool recording() const { return enabled; }
    void setRecording(bool value);
    Q_INVOKABLE void visit(QString path, QString title);
    Q_INVOKABLE void clearHistory();
    Q_INVOKABLE void toggleBookmark(QString path, QString title);
signals:
    void historyChanged();
    void bookmarksChanged();
    void recordingChanged();
private:
    QVariantList recent, saved;
    QVariantMap seen;
    bool enabled;
};
