// Author: kevingeorge
#include "localshareserver.h"
#include <QWebSocketServer>
#include <QWebSocket>
#include <QNetworkInterface>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>
#include <QTcpServer>
#include <QRandomGenerator>
#include <QUrlQuery>
#include <QUuid>
#include <QDateTime>
#include <QtGlobal>
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
#include <QHttpHeaders>
#endif
#include <FileShare/filesharemanager.h>
#include <ClipboardSync/clipboardsyncmanager.h>


LocalShareServer::LocalShareServer(QObject *parent)
    : QObject{parent}
    , webSocketServer(new QWebSocketServer(QStringLiteral("LocalShareServer"), QWebSocketServer::NonSecureMode, this))
    , tcpServer(new QTcpServer(this))
{
    httpServer.route("/", QHttpServerRequest::Method::Get, [this](const QHttpServerRequest &req) {
       return handleMainPage(req);
    });

    // Route "/upload"
    httpServer.route("/upload", QHttpServerRequest::Method::Post, [this](const QHttpServerRequest &request) {
        if (!isAuthorizedRequest(request)) {
            return QHttpServerResponse(QHttpServerResponse::StatusCode::Unauthorized);
        }
        if (fileShareManager) {
            return fileShareManager->handleFileUploadRequest(request);
        }
        return QHttpServerResponse(QHttpServerResponse::StatusCode::InternalServerError);
    });

    // Route "/clipboard"
    httpServer.route("/clipboard", QHttpServerRequest::Method::Get, [this](const QHttpServerRequest &req, QHttpServerResponder &res) {
        if (!isAuthorizedRequest(req)) {
            res.sendResponse(QHttpServerResponse(QHttpServerResponse::StatusCode::Unauthorized));
            return;
        }
        if (clipboardSyncManager) {
            clipboardSyncManager->handleClipboardDataRequest(req, res);
        } else {
            res.sendResponse(QHttpServerResponse(QHttpServerResponse::StatusCode::InternalServerError));
        }
    });

    // Route "/clipboard_push"
    httpServer.route("/clipboard_push", QHttpServerRequest::Method::Post, [this](const QHttpServerRequest &req) {
        if (!isAuthorizedRequest(req)) {
            return QHttpServerResponse(QHttpServerResponse::StatusCode::Unauthorized);
        }
        if (clipboardSyncManager) {
            clipboardSyncManager->onMobileTextReceived(QString::fromUtf8(req.body()));
        }
        return QHttpServerResponse(QHttpServerResponse::StatusCode::Ok);
    });

    httpServer.route("/files", QHttpServerRequest::Method::Get,
                     [this](const QHttpServerRequest &req) {
                         if (!isAuthorizedRequest(req)) {
                             return QHttpServerResponse(QHttpServerResponse::StatusCode::Unauthorized);
                         }
                         if (fileShareManager) {
                             return fileShareManager->handleFileListRequest(req);
                         }
                         return QHttpServerResponse(QHttpServerResponse::StatusCode::InternalServerError);
                     });

    // We use a regex ".*" to capture everything after "/download/"
    httpServer.route(QStringLiteral("/download/.*"), QHttpServerRequest::Method::Get,
                     [this](const QHttpServerRequest &req) {
                         if (!isAuthorizedRequest(req)) {
                             return QHttpServerResponse(QHttpServerResponse::StatusCode::Unauthorized);
                         }
                         if (fileShareManager) {
                             return fileShareManager->handleFileDownloadRequest(req);
                         }
                         return QHttpServerResponse(QHttpServerResponse::StatusCode::InternalServerError);
                     });

    // Route "/notify" - Mobile notification mirroring bridge
    httpServer.route("/notify", QHttpServerRequest::Method::Post, [this](const QHttpServerRequest &req) {
        if (!isAuthorizedRequest(req)) {
            return QHttpServerResponse(QHttpServerResponse::StatusCode::Unauthorized);
        }
        QJsonDocument doc = QJsonDocument::fromJson(req.body());
        if (doc.isObject()) {
            QJsonObject obj = doc.object();
            emit mobileNotificationReceived(
                obj.value(QStringLiteral("title")).toString(QStringLiteral("Mobile Notification")),
                obj.value(QStringLiteral("body")).toString(),
                obj.value(QStringLiteral("app")).toString()
            );
        } else {
            emit mobileNotificationReceived(QStringLiteral("Mobile Notification"), QString::fromUtf8(req.body()), QString());
        }
        return QHttpServerResponse(QHttpServerResponse::StatusCode::Ok);
    });

    // Route "/media" - Remote media & volume control bridge
    httpServer.route("/media", QHttpServerRequest::Method::Post, [this](const QHttpServerRequest &req) {
        if (!isAuthorizedRequest(req)) {
            return QHttpServerResponse(QHttpServerResponse::StatusCode::Unauthorized);
        }
        QString action;
        QJsonDocument doc = QJsonDocument::fromJson(req.body());
        if (doc.isObject()) {
            action = doc.object().value(QStringLiteral("action")).toString();
        }
        if (action.isEmpty()) {
            QUrlQuery query(req.url().query());
            action = query.queryItemValue(QStringLiteral("action"));
        }
        if (action.isEmpty()) {
            return QHttpServerResponse(QHttpServerResponse::StatusCode::BadRequest);
        }
        emit mediaControlRequested(action);
        return QHttpServerResponse(QHttpServerResponse::StatusCode::Ok);
    });


    connect(webSocketServer, &QWebSocketServer::newConnection, this, &LocalShareServer::onNewWebSocketConnection);

    qDebug() << "LocalShareServer initialized.";
}

LocalShareServer::~LocalShareServer()
{
    stopServer();
}

void LocalShareServer::setFileShareManager(FileShareManager* manager) {
    fileShareManager = manager;
}

void LocalShareServer::setClipboardSyncManager(ClipboardSyncManager* manager) {
    clipboardSyncManager = manager;
}

QString LocalShareServer::getPairingPin() const {
    return m_pairingPin;
}

QList<ConnectedDeviceInfo> LocalShareServer::getConnectedDevices() const
{
    return m_deviceInfo.values();
}

void LocalShareServer::disconnectDevice(const QString &deviceId)
{
    for (auto it = m_deviceInfo.begin(); it != m_deviceInfo.end(); ++it) {
        if (it.value().id == deviceId) {
            QWebSocket *client = it.key();
            if (client) {
                client->close(QWebSocketProtocol::CloseCodeNormal, QStringLiteral("Disconnected by host"));
            }
            break;
        }
    }
}

QString LocalShareServer::extractToken(const QHttpServerRequest &request) const
{
    QUrlQuery query(request.url().query());
    QString queryToken = query.queryItemValue(QStringLiteral("token"));
    if (!queryToken.isEmpty()) {
        return queryToken;
    }

    QByteArray headerToken = request.value(QByteArrayLiteral("X-Companion-Token"));
    if (!headerToken.isEmpty()) {
        return QString::fromUtf8(headerToken).trimmed();
    }

    QByteArray cookieHeader = request.value(QByteArrayLiteral("Cookie"));
    if (!cookieHeader.isEmpty()) {
        const QList<QByteArray> cookies = cookieHeader.split(';');
        for (const QByteArray &cookie : cookies) {
            QByteArray trimmed = cookie.trimmed();
            if (trimmed.startsWith("companion_token=")) {
                return QString::fromUtf8(trimmed.mid(16)).trimmed();
            }
        }
    }

    return QString();
}

bool LocalShareServer::isAuthorizedRequest(const QHttpServerRequest &request) const
{
    if (m_pairingPin.isEmpty()) {
        return false;
    }
    return extractToken(request) == m_pairingPin;
}

void LocalShareServer::startServer()
{
    m_httpPort = 8080;
    m_wsPort = 8081;
    m_pairingPin = QString::number(QRandomGenerator::global()->bounded(100000, 1000000));
    
    bool wsStarted = false;
    bool httpListened = false;

    // Try finding open ports up to 8090
    while (!httpListened && m_httpPort <= 8090) {
        httpListened = tcpServer->listen(QHostAddress::Any, m_httpPort);
        if (!httpListened) {
            m_httpPort++;
            m_wsPort++;
        }
    }

    if (httpListened) {
        wsStarted = webSocketServer->listen(QHostAddress::Any, m_wsPort);
    }

    bool httpBound = false;
    if (httpListened) {
        httpBound = httpServer.bind(tcpServer);
    }

    if (wsStarted && httpBound) {
        QStringList ips = getLocalIpAddresses();
        if(ips.isEmpty()) {
            emit serverStatusChanged(false, "Error: No network connection.");
        } else {
            QStringList urls;
            for (const QString &ip : ips) {
                urls.append(QString("http://%1:%2").arg(ip).arg(m_httpPort));
            }
            QString finalUrlString = urls.join("\n");
            emit serverStatusChanged(true, finalUrlString);
            qDebug() << "LocalShareServer started at:\n" << finalUrlString;
        }
    } else {
        stopServer();
        emit serverStatusChanged(false, "Error: Could not start server. Ports busy?");
        qWarning() << "LocalShareServer failed to start on ports" << m_httpPort << "and" << m_wsPort;
    }
}

void LocalShareServer::stopServer()
{
    tcpServer->close();
    webSocketServer->close();
    qDeleteAll(clients);
    clients.clear();
    m_deviceInfo.clear();
    m_pairingPin.clear();
    emit connectedDevicesChanged();
    emit serverStatusChanged(false, "");
    qDebug() << "LocalShareServer stopped.";
}

void LocalShareServer::pushTextToClients(const QString &text)
{
    for (QWebSocket *client : clients) {
        client->sendTextMessage(text);
    }
}

QStringList LocalShareServer::getLocalIpAddresses()
{
    QStringList validIps;

    // First pass: look for a real physical adapter (Ethernet or Wi-Fi)
    for (const QNetworkInterface &interface : QNetworkInterface::allInterfaces()) {
        // Skip virtual and loopback interfaces
        if (!interface.isValid() || interface.type() == QNetworkInterface::Loopback || interface.type() == QNetworkInterface::Virtual) {
            continue;
        }

        QString name = interface.humanReadableName().toLower();
        // Additional filtering for common virtual adapters that might not report as Virtual type
        if (name.contains("vmware") || name.contains("virtual") || name.contains("vbox") || name.contains("wsl") || name.contains("vethernet") || name.contains("hyper-v")) {
            continue;
        }

        for (const QNetworkAddressEntry &entry : interface.addressEntries()) {
            const QHostAddress &addr = entry.ip();
            if (addr.protocol() == QAbstractSocket::IPv4Protocol && !addr.isLoopback() && !addr.toString().startsWith("169.254.")) {
                
                // Extremely common VirtualBox Host-Only subnet. Drop it so it doesn't hijack the QR code.
                if (addr.toString().startsWith("192.168.56.")) {
                    continue;
                }
                
                // If it's a typical Home Wi-Fi or Hotspot, push it to the front so the QR code uses it!
                if (addr.toString().startsWith("192.168.0.") || 
                    addr.toString().startsWith("192.168.1.") || 
                    addr.toString().startsWith("192.168.137.")) {
                    validIps.prepend(addr.toString());
                } else {
                    validIps.append(addr.toString());
                }
            }
        }
    }

    // If we found good physical IPs, return them.
    if (!validIps.isEmpty()) {
        return validIps;
    }

    // Fallback: if we didn't find a "real" adapter, just return all valid IPv4s
    for (const QNetworkInterface &interface : QNetworkInterface::allInterfaces()) {
        for (const QNetworkAddressEntry &entry : interface.addressEntries()) {
            const QHostAddress &addr = entry.ip();
            if (addr.protocol() == QAbstractSocket::IPv4Protocol && !addr.isLoopback() && !addr.toString().startsWith("169.254.")) {
                if (!validIps.contains(addr.toString())) {
                    validIps.append(addr.toString());
                }
            }
        }
    }

    return validIps;
}

// --- PRIVATE HANDLERS ---

QHttpServerResponse LocalShareServer::handleMainPage(const QHttpServerRequest &request)
{
    if (!isAuthorizedRequest(request)) {
        return QHttpServerResponse("text/html", getPinPromptPage().toUtf8());
    }
    QString token = extractToken(request);
    QHttpServerResponse response("text/html", getEmbeddedWebpage(token).toUtf8());
    const QByteArray cookieVal = QString("companion_token=%1; Path=/; SameSite=Lax").arg(m_pairingPin).toUtf8();
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    QHttpHeaders headers = response.headers();
    headers.append(QHttpHeaders::WellKnownHeader::SetCookie, cookieVal);
    response.setHeaders(std::move(headers));
#else
    response.setHeader("Set-Cookie", cookieVal);
#endif
    return response;
}

void LocalShareServer::onNewWebSocketConnection()
{
    QWebSocket *client = webSocketServer->nextPendingConnection();
    if (!client) return;

    QUrlQuery query(client->requestUrl().query());
    QString token = query.queryItemValue(QStringLiteral("token"));
    if (m_pairingPin.isEmpty() || token != m_pairingPin) {
        qWarning() << "Rejected unauthorized WebSocket client:" << client->peerAddress().toString();
        client->close(QWebSocketProtocol::CloseCodePolicyViolated, QStringLiteral("Unauthorized"));
        client->deleteLater();
        return;
    }

    qDebug() << "WebSocket client connected:" << client->peerAddress().toString();
    clients.append(client);

    ConnectedDeviceInfo info;
    info.id = QUuid::createUuid().toString(QUuid::WithoutBraces).left(8);
    info.peerAddress = client->peerAddress().toString();
    if (info.peerAddress.startsWith(QStringLiteral("::ffff:"))) {
        info.peerAddress = info.peerAddress.mid(7);
    }
    QString requestedName = query.queryItemValue(QStringLiteral("name"));
    info.deviceName = requestedName.isEmpty() ? QStringLiteral("Companion Device") : requestedName;
    info.connectedAt = QDateTime::currentDateTime().toString(QStringLiteral("hh:mm:ss"));
    m_deviceInfo.insert(client, info);
    emit connectedDevicesChanged();

    connect(client, &QWebSocket::disconnected, this, &LocalShareServer::onWebSocketDisconnected);
}

void LocalShareServer::onWebSocketDisconnected()
{
    QWebSocket *client = qobject_cast<QWebSocket *>(sender());
    if (client) {
        qDebug() << "WebSocket client disconnected";
        clients.removeAll(client);
        m_deviceInfo.remove(client);
        emit connectedDevicesChanged();
        client->deleteLater();
    }
}

// =================================================================================
// --- EMBEDDED WEBPAGE (This is the same as before) ---
// =================================================================================

QString LocalShareServer::getPinPromptPage() const
{
    return R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>windows-companion — Pairing</title>
    <style>
        body { font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; background: #f4f7f6; color: #333; display: flex; align-items: center; justify-content: center; min-height: 100vh; margin: 0; padding: 1em; }
        .card { background: #fff; border-radius: 12px; box-shadow: 0 4px 16px rgba(0,0,0,0.08); padding: 2em; max-width: 360px; width: 100%; text-align: center; }
        h2 { margin-top: 0; }
        input { width: 100%; padding: 12px; font-size: 1.25em; text-align: center; letter-spacing: 0.25em; border: 1px solid #d0d7de; border-radius: 8px; box-sizing: border-box; margin: 1em 0; }
        button { width: 100%; padding: 12px; background: #0078d4; color: #fff; border: none; border-radius: 8px; font-size: 1em; font-weight: 600; cursor: pointer; }
        button:hover { background: #005a9e; }
    </style>
</head>
<body>
    <div class="card">
        <h2>windows-companion</h2>
        <p style="color:#666; font-size:0.95em;">Enter the 6-digit Pairing PIN shown on your PC to connect.</p>
        <form onsubmit="pair(event)">
            <input id="pinInput" type="text" inputmode="numeric" pattern="[0-9]*" maxlength="6" placeholder="000000" required autofocus>
            <button type="submit">Connect</button>
        </form>
    </div>
    <script>
        function pair(e) {
            e.preventDefault();
            const pin = document.getElementById('pinInput').value.trim();
            if (!pin) return;
            document.cookie = 'companion_token=' + encodeURIComponent(pin) + '; path=/; SameSite=Lax';
            window.location.href = '/?token=' + encodeURIComponent(pin);
        }
    </script>
</body>
</html>
    )HTML";
}

QString LocalShareServer::getEmbeddedWebpage(const QString &token) const
{
    QString html = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>windows-companion File Share</title>
    <style>
        :root {
            --bg-color: #f4f7f6;
            --card-bg: #ffffff;
            --primary: #007aff;
            --text-color: #333;
            --border-color: #e0e0e0;
        }
        body {
            font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
            margin: 0; padding: 1.5em; background: var(--bg-color); color: var(--text-color);
        }
        h2 { margin-top: 0; color: #000; }
        .container {
            max-width: 700px; margin: 0 auto;
        }
        .card {
            background: var(--card-bg);
            border-radius: 12px;
            box-shadow: 0 4px 12px rgba(0,0,0,0.05);
            margin-bottom: 1.5em;
            padding: 1.5em;
        }
        .file-label {
            display: block;
            padding: 12px;
            background: #f9f9f9;
            border: 2px dashed var(--border-color);
            border-radius: 8px;
            text-align: center;
            cursor: pointer;
            font-weight: 500;
        }
        .file-label:hover {
            border-color: var(--primary);
            background: #f0f8ff;
        }
        #fileInput { display: none; }
        #fileList { margin-top: 1em; }
        #fileList div {
            font-size: 0.9em;
            padding: 5px;
        }
        .button {
            display: inline-block; padding: 12px 20px; background: var(--primary);
            color: #fff; text-align: center; border-radius: 8px;
            cursor: pointer; font-weight: 500; text-decoration: none;
            border: none; font-size: 1em;
            width: 100%; box-sizing: border-box;
        }
        .button:hover { background: #0056b3; }
        #uploadStatus {
            margin-top: 1em; font-weight: 500; text-align: center;
            font-size: 0.9em;
        }

        /* Download List Styles */
        #downloadList { list-style: none; padding: 0; }
        #downloadList li {
            display: flex;
            justify-content: space-between;
            align-items: center;
            padding: 12px;
            border-bottom: 1px solid var(--border-color);
        }
        #downloadList li:last-child { border-bottom: none; }
        #downloadList a {
            text-decoration: none;
            color: var(--primary);
            font-weight: 500;
        }
        #downloadList a:hover { text-decoration: underline; }

        textarea {
            width: 100%;
            height: 100px;
            border: 1px solid var(--border-color);
            border-radius: 8px;
            padding: 10px;
            box-sizing: border-box;
            font-family: inherit;
            margin-bottom: 10px;
            resize: vertical;
        }

    </style>
</head>
<body>
    <div class="container">
        <div class="card">
            <h2>Clipboard Sync</h2>
            <p style="font-size:0.9em; color:#666;">Push text directly to your PC's clipboard.</p>
            <textarea id="clipboardInput" placeholder="Type or paste text here..."></textarea>
            <button class="button" id="pushClipboardButton" style="background: #34c759;">Push to PC</button>
            <div id="clipboardStatus" style="margin-top: 1em; text-align: center; font-size: 0.9em;"></div>
        </div>

        <div class="card">
            <h2>Media Remote</h2>
            <p style="font-size:0.9em; color:#666;">Control PC media playback and volume.</p>
            <div style="display:grid; grid-template-columns: repeat(3, 1fr); gap:8px;">
                <button class="button" onclick="sendMedia('prev')">⏮ Prev</button>
                <button class="button" onclick="sendMedia('play_pause')">⏯ Play/Pause</button>
                <button class="button" onclick="sendMedia('next')">⏭ Next</button>
                <button class="button" style="background:#555;" onclick="sendMedia('vol_down')">🔉 Vol -</button>
                <button class="button" style="background:#555;" onclick="sendMedia('mute')">🔇 Mute</button>
                <button class="button" style="background:#555;" onclick="sendMedia('vol_up')">🔊 Vol +</button>
            </div>
            <div id="mediaStatus" style="margin-top:0.8em; text-align:center; font-size:0.85em;"></div>
        </div>

        <div class="card">
            <h2>Upload to PC</h2>
            <label for="fileInput" class="file-label" id="dropArea">
                Tap to select files, or drag & drop
            </label>
            <input type="file" id="fileInput" multiple> <div id="fileList"></div>
            <button class="button" id="uploadButton">Upload Files</button>
            <div id="uploadStatus"></div>
        </div>

        <div class="card">
            <h2>Download from PC</h2>
            <p style="font-size:0.9em; color:#666;">Files from your PC's shared folder will appear here.</p>
            <ul id="downloadList">
                <li>(Downloads will appear here...)</li>
            </ul>
        </div>
    </div>

    <script>
        const COMPANION_TOKEN = "__COMPANION_TOKEN__";
        const fileInput = document.getElementById('fileInput');
        const uploadButton = document.getElementById('uploadButton');
        const uploadStatus = document.getElementById('uploadStatus');
        const fileList = document.getElementById('fileList');
        const dropArea = document.getElementById('dropArea');
        let filesToUpload = [];

        // --- File Input & Drag/Drop Logic ---
        function updateFileDisplay() {
            if (filesToUpload.length === 0) {
                fileList.innerHTML = '';
                dropArea.innerText = 'Tap to select files, or drag & drop';
                return;
            }
            dropArea.innerText = `${filesToUpload.length} file(s) selected:`;
            let listHtml = '';
            for (const file of filesToUpload) {
                listHtml += `<div>${file.name} (${(file.size / 1024 / 1024).toFixed(2)} MB)</div>`;
            }
            fileList.innerHTML = listHtml;
        }

        fileInput.onchange = (e) => {
            filesToUpload = Array.from(e.target.files);
            updateFileDisplay();
        };

        ['dragenter', 'dragover', 'dragleave', 'drop'].forEach(eventName => {
            dropArea.addEventListener(eventName, e => {
                e.preventDefault();
                e.stopPropagation();
            }, false);
        });
        ['dragenter', 'dragover'].forEach(eventName => {
            dropArea.addEventListener(eventName, () => dropArea.classList.add('hover'), false);
        });
        ['dragleave', 'drop'].forEach(eventName => {
            dropArea.addEventListener(eventName, () => dropArea.classList.remove('hover'), false);
        });

        dropArea.addEventListener('drop', e => {
            filesToUpload = Array.from(e.dataTransfer.files);
            updateFileDisplay();
        }, false);


        // --- File Upload Logic ---
        uploadButton.onclick = async (e) => {
            e.preventDefault();
            if (filesToUpload.length === 0) {
                uploadStatus.textContent = 'Please select files first.';
                uploadStatus.style.color = 'red';
                return;
            }

            uploadStatus.textContent = `Uploading 1 of ${filesToUpload.length}...`;
            uploadStatus.style.color = 'blue';

            for (let i = 0; i < filesToUpload.length; i++) {
                const file = filesToUpload[i];
                uploadStatus.textContent = `Uploading ${i + 1} of ${filesToUpload.length}: ${file.name}...`;

                // Use an async function to read the file and upload
                try {
                    // Send raw bytes!
                    const response = await fetch('/upload?filename=' + encodeURIComponent(file.name), {
                        method: 'POST',
                        headers: { 'X-Companion-Token': COMPANION_TOKEN },
                        body: file
                    });
                    if (!response.ok) {
                        throw new Error(`Upload failed for ${file.name}`);
                    }
                } catch (err) {
                    uploadStatus.textContent = `Error: Could not upload ${file.name}.`;
                    uploadStatus.style.color = 'red';
                    return; // Stop on first error
                }
            }

            uploadStatus.textContent = `Success! ${filesToUpload.length} file(s) uploaded to PC.`;
            uploadStatus.style.color = 'green';
            filesToUpload = [];
            fileInput.value = null; // Clear the input
            updateFileDisplay();
        };

        // --- Download Logic (Placeholder) ---
        const downloadList = document.getElementById('downloadList');
        function loadDownloadableFiles() {
            fetch('/files', { headers: { 'X-Companion-Token': COMPANION_TOKEN } })
                .then(res => res.json())
                .then(files => {
                    downloadList.innerHTML = ''; // Clear placeholder
                    if (!Array.isArray(files) || files.length === 0) {
                         downloadList.innerHTML = '<li>No files found in shared folder.</li>';
                         return;
                    }
                    files.forEach(filename => {
                        const li = document.createElement('li');
                        const nameSpan = document.createElement('span');
                        nameSpan.textContent = filename;
                        const link = document.createElement('a');
                        link.href = '/download/' + encodeURIComponent(filename) + '?token=' + encodeURIComponent(COMPANION_TOKEN);
                        link.setAttribute('download', filename);
                        link.textContent = 'Download';
                        li.appendChild(nameSpan);
                        li.appendChild(link);
                        downloadList.appendChild(li);
                    });
                })
                .catch(err => {
                    console.error(err);
                    downloadList.innerHTML = '<li>Error loading files.</li>';
                });
        }

        // Load files when the page opens
        loadDownloadableFiles();

        // --- Clipboard Push Logic ---
        const pushClipboardButton = document.getElementById('pushClipboardButton');
        const clipboardInput = document.getElementById('clipboardInput');
        const clipboardStatus = document.getElementById('clipboardStatus');

        pushClipboardButton.onclick = async (e) => {
            e.preventDefault();
            const text = clipboardInput.value;
            if (!text) return;

            pushClipboardButton.innerText = "Pushing...";
            try {
                const res = await fetch('/clipboard_push', {
                    method: 'POST',
                    headers: { 'X-Companion-Token': COMPANION_TOKEN },
                    body: text
                });
                if (res.ok) {
                    clipboardStatus.textContent = "Copied to PC Clipboard!";
                    clipboardStatus.style.color = "green";
                    setTimeout(() => clipboardStatus.textContent = "", 3000);
                } else {
                    throw new Error("Failed");
                }
            } catch(e) {
                clipboardStatus.textContent = "Error pushing to PC.";
                clipboardStatus.style.color = "red";
            }
            pushClipboardButton.innerText = "Push to PC";
        };

        async function sendMedia(action) {
            const mediaStatus = document.getElementById('mediaStatus');
            try {
                const res = await fetch('/media', {
                    method: 'POST',
                    headers: {
                        'Content-Type': 'application/json',
                        'X-Companion-Token': COMPANION_TOKEN
                    },
                    body: JSON.stringify({ action })
                });
                mediaStatus.textContent = res.ok ? `Sent: ${action}` : 'Unauthorized or failed';
                mediaStatus.style.color = res.ok ? 'green' : 'red';
            } catch (err) {
                mediaStatus.textContent = 'Connection error';
                mediaStatus.style.color = 'red';
            }
        }

    </script>
</body>
</html>
    )HTML";
    html.replace(QStringLiteral("__COMPANION_TOKEN__"), token);
    return html;
}


