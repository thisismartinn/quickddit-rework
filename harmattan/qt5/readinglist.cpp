#include "readinglist.h"
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSettings>

namespace {
bool valid(const QString &path)
{
    static const QRegularExpression re("^/r/[a-zA-Z0-9_]{1,32}/comments/[a-zA-Z0-9]+/\\z");
    return re.match(path).hasMatch();
}

QVariantMap entry(const QString &path, const QString &title)
{
    return {{"path", path}, {"title", title.isEmpty() ? path : title.left(512)}};
}

QVariantList readEntries(const QString &key)
{
    const auto list = QJsonDocument::fromJson(QSettings().value(key).toByteArray()).toVariant().toList();
    QVariantList result;
    for (const auto &v : list) {
        const auto row = v.toMap();
        const auto path = row.value("path").toString();
        if (valid(path)) result.append(entry(path, row.value("title").toString()));
    }
    return result;
}

void store(const QString &key, const QVariantList &rows)
{
    if (rows.isEmpty()) QSettings().remove(key);
    else QSettings().setValue(key, QJsonDocument::fromVariant(rows).toJson(QJsonDocument::Compact));
}

bool removePath(QVariantList &rows, const QString &path)
{
    for (int i = 0; i < rows.size(); ++i) {
        if (rows.at(i).toMap().value("path").toString() == path) {
            rows.removeAt(i);
            return true;
        }
    }
    return false;
}
}

ReadingList::ReadingList() : recent(readEntries("local/history")), saved(readEntries("local/bookmarks")),
    enabled(QSettings().value("local/recording", true).toBool())
{
    for (const auto &v : recent) seen.insert(v.toMap().value("path").toString(), true);
}

void ReadingList::setRecording(bool value)
{
    if (enabled == value) return;
    enabled = value;
    QSettings().setValue("local/recording", enabled);
    emit recordingChanged();
}

void ReadingList::visit(QString path, QString title)
{
    if (!enabled || !valid(path)) return;
    removePath(recent, path);
    recent.prepend(entry(path, title));
    seen.insert(path, true);
    while (recent.size() > 200) seen.remove(recent.takeLast().toMap().value("path").toString());
    store("local/history", recent);
    emit historyChanged();
}

void ReadingList::clearHistory()
{
    seen.clear();
    recent.clear();
    store("local/history", recent);
    emit historyChanged();
}

void ReadingList::toggleBookmark(QString path, QString title)
{
    if (!valid(path)) return;
    if (!removePath(saved, path)) saved.prepend(entry(path, title));
    store("local/bookmarks", saved);
    emit bookmarksChanged();
}
