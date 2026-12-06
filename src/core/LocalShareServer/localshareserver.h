#ifndef LOCALSHARESERVER_H
#define LOCALSHARESERVER_H

#include <QObject>
#include <QHttpServer>
#include <QList>
#include <QMap>
#include <QHttpServerResponder>

class QWebSocketServer;
class QWebSocket;
class QTcpServer;
class FileShareManager;
struct QHttpServerRequest;
class ClipboardSyncManager;

struct ConnectedDeviceInfo {
    QString id;
    QString peerAddress;
    QString deviceName;
    QString connectedAt;
};

class LocalShareServer : public QObject
{
    Q_OBJECT
public:
    explicit LocalShareServer(QObject *parent = nullptr);
    ~LocalShareServer();

    static QStringList getLocalIpAddresses();
    void setFileShareManager(FileShareManager* manager);
    void setClipboardSyncManager(ClipboardSyncManager* manager);
    QString getPairingPin() const;
    QList<ConnectedDeviceInfo> getConnectedDevices() const;
    void disconnectDevice(const QString &deviceId);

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
    void connectedDevicesChanged();
    void mobileNotificationReceived(const QString &title, const QString &body, const QString &appName);
    void mediaControlRequested(const QString &action);

private slots:
    // --- WebSocket Logic ---
    void onNewWebSocketConnection();
    void onWebSocketDisconnected();

private:
    QHttpServerResponse handleMainPage(const QHttpServerRequest &request);
    QString getEmbeddedWebpage(const QString &token) const;
    QString getPinPromptPage() const;
    QString extractToken(const QHttpServerRequest &request) const;
    bool isAuthorizedRequest(const QHttpServerRequest &request) const;

    QHttpServer httpServer;
    QWebSocketServer* webSocketServer;
    QTcpServer* tcpServer;
    FileShareManager* fileShareManager = nullptr;
    ClipboardSyncManager* clipboardSyncManager = nullptr;

    quint16 m_httpPort = 8080;
    quint16 m_wsPort = 8081;
    QString m_pairingPin;

    QList<QWebSocket*> clients;
    QMap<QWebSocket*, ConnectedDeviceInfo> m_deviceInfo;
};

#endif // LOCALSHARESERVER_H
