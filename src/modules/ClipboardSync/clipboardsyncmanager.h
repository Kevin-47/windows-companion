// Author: kevingeorge
#ifndef CLIPBOARDSYNCMANAGER_H
#define CLIPBOARDSYNCMANAGER_H

#include <QObject>
#include <QHttpServerResponder>
#include <QImage>
#include "clipboardhistorystore.h"

struct QHttpServerRequest;

class ClipboardSyncManager : public QObject
{
    Q_OBJECT
public:
    explicit ClipboardSyncManager(QObject *parent = nullptr);
    ClipboardHistoryStore* getHistoryStore() const { return historyStore; }

public slots:
    /**
     * @brief Slot connected to AppController. Updates the cached clipboard text.
     */
    void updateClipboardText(const QString &text, const QString &source = QStringLiteral("pc"));
    void updateClipboardImage(const QImage &image, const QString &source = QStringLiteral("pc"));

    /**
     * @brief Slot connected to LocalShareServer::clipboardDataRequest.
     * Responds to web clients asking for the current clipboard.
     */
    void handleClipboardDataRequest(const QHttpServerRequest &request, QHttpServerResponder &responder);
    void onMobileTextReceived(const QString &text);

private:
    QString currentClipboardText;
    ClipboardHistoryStore *historyStore = nullptr;

signals:
    void pcClipboardUpdateRequested(const QString &text);
};

#endif // CLIPBOARDSYNCMANAGER_H
