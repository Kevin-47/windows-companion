// Author: kevingeorge
#include "filesharemanager.h"

// --- Qt Network Includes ---
#include <QHttpServer>
#include <QHttpServerRequest>
#include <QHttpServerResponse>
#include <QWebSocketServer>
#include <QWebSocket>
#include <QNetworkInterface> // For getting the IP address

// --- JSON & File Includes ---
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QSettings>
#include <QDebug>
#include <QJsonArray>
#include <QUrlQuery>

FileShareManager::FileShareManager(QObject *parent)
    : QObject{parent}
{
    QSettings settings;
    m_shareDirectory = settings.value("fileShareDirectory", getDownloadsPath()).toString();
    if (m_shareDirectory.isEmpty() || !QDir(m_shareDirectory).exists()) {
        m_shareDirectory = getDownloadsPath();
    }
    qDebug() << "FileShareManager initialized. Share directory:" << m_shareDirectory;
}

QString FileShareManager::getShareDirectory() const
{
    if (!m_shareDirectory.isEmpty() && QDir(m_shareDirectory).exists()) {
        return m_shareDirectory;
    }
    return getDownloadsPath();
}

void FileShareManager::setShareDirectory(const QString &path)
{
    if (path.isEmpty() || !QDir(path).exists()) {
        return;
    }
    m_shareDirectory = QDir::cleanPath(path);
    QSettings settings;
    settings.setValue("fileShareDirectory", m_shareDirectory);
    emit newNotification(QString("Shared folder set to: %1").arg(m_shareDirectory));
}


QHttpServerResponse FileShareManager::handleFileUploadRequest(const QHttpServerRequest &request)
{
    // Retrieve and sanitize filename from query parameters
    QUrlQuery query(request.url().query());
    QString rawFileName = query.queryItemValue("filename");
    QString fileName = QFileInfo(rawFileName).fileName();

    if (fileName.isEmpty() || fileName == "." || fileName == "..") {
        qWarning() << "FileShareManager: Received upload request with invalid filename:" << rawFileName;
        return QHttpServerResponse(QHttpServerResponse::StatusCode::BadRequest);
    }

    // The body contains the raw file bytes! No Base64 or JSON parsing needed.
    QByteArray fileData = request.body();

    if (fileData.isEmpty()) {
        qWarning() << "FileShareManager: Received empty file upload.";
        return QHttpServerResponse(QHttpServerResponse::StatusCode::BadRequest);
    }

    QString savePath = getShareDirectory();
    QString fullFilePath = savePath + "/" + fileName;

    // Atomic file write using QSaveFile
    QSaveFile file(fullFilePath);
    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "FileShareManager: Could not open file for writing:" << fullFilePath;
        emit newNotification(QString("Error: Could not save file %1.").arg(fileName));
        return QHttpServerResponse(QHttpServerResponse::StatusCode::InternalServerError);
    }

    const qint64 written = file.write(fileData);
    if (written != fileData.size() || !file.commit()) {
        qWarning() << "FileShareManager: Failed to commit file:" << fullFilePath;
        emit newNotification(QString("Error: Could not save file %1.").arg(fileName));
        return QHttpServerResponse(QHttpServerResponse::StatusCode::InternalServerError);
    }

    qDebug() << "File saved to" << fullFilePath;

    // Emit a success notification for the UI
    emit newNotification(QString("File '%1' received!").arg(fileName));
    return QHttpServerResponse(QHttpServerResponse::StatusCode::Ok);
}


QString FileShareManager::getDownloadsPath() const
{
    QString savePath = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    if(savePath.isEmpty()) {
        savePath = QDir::homePath(); // Fallback
    }
    return savePath;
}


QHttpServerResponse FileShareManager::handleFileListRequest(const QHttpServerRequest &request)
{
    Q_UNUSED(request);

    QDir shareDir(getShareDirectory());
    QStringList fileList = shareDir.entryList(QDir::Files); // Get all files

    QJsonArray jsonArray;
    for (const QString &file : fileList) {
        jsonArray.append(file);
    }

    // Send the JSON array as the response
    return QHttpServerResponse(jsonArray);
}

QHttpServerResponse FileShareManager::handleFileDownloadRequest(const QHttpServerRequest &request)
{
    // Get the filename from the path
    // The path will be "/download/filename.txt"
    QString filename = QUrl::fromPercentEncoding(request.url().path().mid(10).toUtf8()); // After "/download/"

    if (filename.isEmpty() || filename.contains("..") || filename.contains("/") || filename.contains("\\")) {
        qWarning() << "FileShareManager: Denied unsafe file request:" << filename;
        return QHttpServerResponse(QHttpServerResponse::StatusCode::BadRequest);
    }

    QString fullPath = getShareDirectory() + "/" + filename;
    QFile file(fullPath);
    if (!file.exists()) {
        qWarning() << "FileShareManager: Requested file not found:" << fullPath;
        return QHttpServerResponse(QHttpServerResponse::StatusCode::NotFound);
    }

    qDebug() << "Sending file:" << fullPath;

    // Directly return the response object created from the file
    return QHttpServerResponse::fromFile(fullPath);
}
