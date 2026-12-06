// Author: kevingeorge
#include "clipboardhistorystore.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QStandardPaths>
#include <QDir>
#include <QDateTime>
#include <QBuffer>
#include <QVariant>
#include <QDebug>

ClipboardHistoryStore::ClipboardHistoryStore(QObject *parent)
    : QObject(parent)
    , m_connectionName(QStringLiteral("windows_companion_clipboard_db"))
{
}

ClipboardHistoryStore::~ClipboardHistoryStore()
{
    if (QSqlDatabase::contains(m_connectionName)) {
        QSqlDatabase::database(m_connectionName).close();
        QSqlDatabase::removeDatabase(m_connectionName);
    }
}

bool ClipboardHistoryStore::initialize()
{
    if (m_initialized) {
        return true;
    }

    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir dir(dataDir);
    if (!dir.exists()) {
        dir.mkpath(QStringLiteral("."));
    }

    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    db.setDatabaseName(dataDir + QStringLiteral("/clipboard_history.db"));

    if (!db.open()) {
        qWarning() << "ClipboardHistoryStore: Failed to open SQLite DB:" << db.lastError().text();
        return false;
    }

    QSqlQuery query(db);
    const QString createSql = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS clipboard_items ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "content TEXT NOT NULL, "
        "content_type TEXT NOT NULL DEFAULT 'text', "
        "image_data BLOB, "
        "pinned INTEGER NOT NULL DEFAULT 0, "
        "source TEXT NOT NULL DEFAULT 'pc', "
        "created_at TEXT NOT NULL)"
    );

    if (!query.exec(createSql)) {
        qWarning() << "ClipboardHistoryStore: Failed to create table:" << query.lastError().text();
        return false;
    }

    m_initialized = true;
    return true;
}

qint64 ClipboardHistoryStore::addTextItem(const QString &text, const QString &source)
{
    if (!m_initialized && !initialize()) {
        return -1;
    }
    if (text.trimmed().isEmpty()) {
        return -1;
    }

    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    const QString now = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);

    // Avoid consecutive duplicate entries by bumping timestamp if latest matches
    QSqlQuery checkQuery(db);
    if (checkQuery.exec(QStringLiteral("SELECT id, content, content_type FROM clipboard_items ORDER BY id DESC LIMIT 1")) && checkQuery.next()) {
        if (checkQuery.value(2).toString() == QLatin1String("text") && checkQuery.value(1).toString() == text) {
            qint64 existingId = checkQuery.value(0).toLongLong();
            QSqlQuery updateQuery(db);
            updateQuery.prepare(QStringLiteral("UPDATE clipboard_items SET created_at = :ts, source = :src WHERE id = :id"));
            updateQuery.bindValue(QStringLiteral(":ts"), now);
            updateQuery.bindValue(QStringLiteral(":src"), source);
            updateQuery.bindValue(QStringLiteral(":id"), existingId);
            updateQuery.exec();
            emit historyChanged();
            return existingId;
        }
    }

    QSqlQuery insertQuery(db);
    insertQuery.prepare(QStringLiteral(
        "INSERT INTO clipboard_items (content, content_type, pinned, source, created_at) "
        "VALUES (:content, 'text', 0, :source, :created_at)"
    ));
    insertQuery.bindValue(QStringLiteral(":content"), text);
    insertQuery.bindValue(QStringLiteral(":source"), source);
    insertQuery.bindValue(QStringLiteral(":created_at"), now);

    if (!insertQuery.exec()) {
        qWarning() << "ClipboardHistoryStore: Insert text failed:" << insertQuery.lastError().text();
        return -1;
    }

    qint64 newId = insertQuery.lastInsertId().toLongLong();
    pruneOldUnpinned();
    emit historyChanged();
    return newId;
}

qint64 ClipboardHistoryStore::addImageItem(const QImage &image, const QString &source)
{
    if (!m_initialized && !initialize()) {
        return -1;
    }
    if (image.isNull()) {
        return -1;
    }

    QByteArray pngBytes;
    QBuffer buffer(&pngBytes);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "PNG");

    if (pngBytes.isEmpty()) {
        return -1;
    }

    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    const QString now = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    const QString summary = QStringLiteral("[Image %1x%2]").arg(image.width()).arg(image.height());

    QSqlQuery insertQuery(db);
    insertQuery.prepare(QStringLiteral(
        "INSERT INTO clipboard_items (content, content_type, image_data, pinned, source, created_at) "
        "VALUES (:content, 'image', :image_data, 0, :source, :created_at)"
    ));
    insertQuery.bindValue(QStringLiteral(":content"), summary);
    insertQuery.bindValue(QStringLiteral(":image_data"), pngBytes);
    insertQuery.bindValue(QStringLiteral(":source"), source);
    insertQuery.bindValue(QStringLiteral(":created_at"), now);

    if (!insertQuery.exec()) {
        qWarning() << "ClipboardHistoryStore: Insert image failed:" << insertQuery.lastError().text();
        return -1;
    }

    qint64 newId = insertQuery.lastInsertId().toLongLong();
    pruneOldUnpinned();
    emit historyChanged();
    return newId;
}

QList<ClipboardHistoryItem> ClipboardHistoryStore::getItems(const QString &searchQuery, int limit) const
{
    QList<ClipboardHistoryItem> items;
    if (!m_initialized) {
        return items;
    }

    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    QSqlQuery query(db);

    if (searchQuery.trimmed().isEmpty()) {
        query.prepare(QStringLiteral(
            "SELECT id, content, content_type, image_data, pinned, source, created_at "
            "FROM clipboard_items ORDER BY pinned DESC, id DESC LIMIT :limit"
        ));
    } else {
        query.prepare(QStringLiteral(
            "SELECT id, content, content_type, image_data, pinned, source, created_at "
            "FROM clipboard_items WHERE content LIKE :q "
            "ORDER BY pinned DESC, id DESC LIMIT :limit"
        ));
        query.bindValue(QStringLiteral(":q"), QStringLiteral("%") + searchQuery.trimmed() + QStringLiteral("%"));
    }
    query.bindValue(QStringLiteral(":limit"), limit);

    if (!query.exec()) {
        qWarning() << "ClipboardHistoryStore: Query failed:" << query.lastError().text();
        return items;
    }

    while (query.next()) {
        ClipboardHistoryItem item;
        item.id = query.value(0).toLongLong();
        item.content = query.value(1).toString();
        item.contentType = query.value(2).toString();
        item.imageData = query.value(3).toByteArray();
        item.pinned = query.value(4).toInt() != 0;
        item.source = query.value(5).toString();
        item.createdAt = query.value(6).toString();
        items.append(item);
    }

    return items;
}

bool ClipboardHistoryStore::togglePin(qint64 id)
{
    if (!m_initialized) {
        return false;
    }
    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    QSqlQuery query(db);
    query.prepare(QStringLiteral("UPDATE clipboard_items SET pinned = CASE WHEN pinned = 1 THEN 0 ELSE 1 END WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), id);
    if (query.exec()) {
        emit historyChanged();
        return true;
    }
    return false;
}

bool ClipboardHistoryStore::deleteItem(qint64 id)
{
    if (!m_initialized) {
        return false;
    }
    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    QSqlQuery query(db);
    query.prepare(QStringLiteral("DELETE FROM clipboard_items WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), id);
    if (query.exec()) {
        emit historyChanged();
        return true;
    }
    return false;
}

bool ClipboardHistoryStore::clearUnpinned()
{
    if (!m_initialized) {
        return false;
    }
    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    QSqlQuery query(db);
    if (query.exec(QStringLiteral("DELETE FROM clipboard_items WHERE pinned = 0"))) {
        emit historyChanged();
        return true;
    }
    return false;
}

void ClipboardHistoryStore::pruneOldUnpinned(int maxUnpinned)
{
    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    QSqlQuery query(db);
    query.prepare(QStringLiteral(
        "DELETE FROM clipboard_items WHERE pinned = 0 AND id NOT IN ("
        "SELECT id FROM clipboard_items WHERE pinned = 0 ORDER BY id DESC LIMIT :max)"
    ));
    query.bindValue(QStringLiteral(":max"), maxUnpinned);
    query.exec();
}
