// Author: kevingeorge
#ifndef CLIPBOARDHISTORYSTORE_H
#define CLIPBOARDHISTORYSTORE_H

#include <QObject>
#include <QString>
#include <QList>
#include <QImage>
#include <QByteArray>

struct ClipboardHistoryItem {
    qint64 id = -1;
    QString content;
    QString contentType; // "text" or "image"
    QByteArray imageData;
    bool pinned = false;
    QString source;      // "pc", "mobile", "ai"
    QString createdAt;
};

class ClipboardHistoryStore : public QObject
{
    Q_OBJECT
public:
    explicit ClipboardHistoryStore(QObject *parent = nullptr);
    ~ClipboardHistoryStore();

    bool initialize();
    qint64 addTextItem(const QString &text, const QString &source = QStringLiteral("pc"));
    qint64 addImageItem(const QImage &image, const QString &source = QStringLiteral("pc"));

    QList<ClipboardHistoryItem> getItems(const QString &searchQuery = QString(), int limit = 200) const;
    bool togglePin(qint64 id);
    bool deleteItem(qint64 id);
    bool clearUnpinned();

signals:
    void historyChanged();

private:
    void pruneOldUnpinned(int maxUnpinned = 200);
    QString m_connectionName;
    bool m_initialized = false;
};

#endif // CLIPBOARDHISTORYSTORE_H
