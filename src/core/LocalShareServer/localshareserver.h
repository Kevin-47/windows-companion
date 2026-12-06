#ifndef LOCALSHARESERVER_H
#define LOCALSHARESERVER_H

#include <QObject>
#include <QHttpServer>
#include <QList>
#include <QHttpServerResponder>

class QWebSocketServer;
class QWebSocket;
class QTcpServer;
class FileShareManager;
struct QHttpServerRequest;
class ClipboardSyncManager;

class LocalShareServer : public QObject
{
    Q_OBJECT
public:
    explicit LocalShareServer(QObject *parent = nullptr);
    ~LocalShareServer();

    static QStringList getLocalIpAddresses();
    void setFileShareManager(FileShareManager* manager);
    void setClipboardSyncManager(ClipboardSyncManager* manager);

public slots:
    void startServer();
    void stopServer();

    // --- Data Pushing ---
    /**
     * @brief Pushes a string to all connected web clients.
     * (Used by ClipboardSyncManager)
     */
    void pushTextToClients(const QString &text);

signals:
    void serverStatusChanged(bool running, const QString &serverUrl);

private slots:
    // --- WebSocket Logic ---
    void onNewWebSocketConnection();
    void onWebSocketDisconnected();

private:
    QHttpServerResponse handleMainPage(const QHttpServerRequest &request);
    QString getEmbeddedWebpage() const;

    QHttpServer httpServer;
    QWebSocketServer* webSocketServer;
    QTcpServer* tcpServer;
    FileShareManager* fileShareManager = nullptr;
    ClipboardSyncManager* clipboardSyncManager = nullptr;

    quint16 m_httpPort = 8080;
    quint16 m_wsPort = 8081;

    QList<QWebSocket*> clients;
};

#endif // LOCALSHARESERVER_H
