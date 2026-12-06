// Author: kevingeorge
#include "clipboardsyncmanager.h"
#include <QHttpServerRequest>
#include <QHttpServerResponse> // Needed for sending the response
#include <QJsonObject>
#include <QDebug>

ClipboardSyncManager::ClipboardSyncManager(QObject *parent)
    : QObject{parent}
    , historyStore(new ClipboardHistoryStore(this))
{
    historyStore->initialize();
    qDebug() << "ClipboardSyncManager initialized.";
}

void ClipboardSyncManager::updateClipboardText(const QString &text, const QString &source)
{
    currentClipboardText = text;
    if (historyStore) {
        historyStore->addTextItem(text, source);
    }
    // We don't push here; AppController tells LocalShareServer to push
}

void ClipboardSyncManager::updateClipboardImage(const QImage &image, const QString &source)
{
    if (historyStore && !image.isNull()) {
        historyStore->addImageItem(image, source);
    }
}

void ClipboardSyncManager::handleClipboardDataRequest(const QHttpServerRequest &request, QHttpServerResponder &responder)
{
    Q_UNUSED(request); // We don't need the request details for this

    qDebug() << "ClipboardSyncManager: Responding to clipboard request.";

    // Create a simple JSON object: { "clipboard": "the text" }
    QJsonObject obj;
    obj["clipboard"] = currentClipboardText;

    responder.sendResponse(QHttpServerResponse(obj));
}

void ClipboardSyncManager::onMobileTextReceived(const QString &text)
{
    qDebug() << "ClipboardSyncManager: Received text from mobile.";
    currentClipboardText = text;
    if (historyStore) {
        historyStore->addTextItem(text, QStringLiteral("mobile"));
    }
    emit pcClipboardUpdateRequested(text);
}
