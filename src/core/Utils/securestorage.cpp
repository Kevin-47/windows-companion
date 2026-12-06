// Author: kevingeorge
#include "securestorage.h"
#include <QByteArray>
#include <QSettings>

#ifdef Q_OS_WIN
#include <windows.h>
#include <wincrypt.h>
#endif

bool SecureStorage::saveSecret(const QString &key, const QString &value)
{
    QSettings settings;
    const QString encryptedKey = QStringLiteral("encrypted_") + key;

    if (value.isEmpty()) {
        settings.remove(encryptedKey);
        settings.remove(key);
        return true;
    }

#ifdef Q_OS_WIN
    QByteArray utf8 = value.toUtf8();
    DATA_BLOB inputBlob;
    inputBlob.pbData = reinterpret_cast<BYTE *>(utf8.data());
    inputBlob.cbData = static_cast<DWORD>(utf8.size());

    DATA_BLOB outputBlob{};
    if (CryptProtectData(&inputBlob, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &outputBlob)) {
        QByteArray encryptedBytes(reinterpret_cast<const char *>(outputBlob.pbData), static_cast<int>(outputBlob.cbData));
        LocalFree(outputBlob.pbData);
        settings.setValue(encryptedKey, QString::fromLatin1(encryptedBytes.toBase64()));
        settings.remove(key); // Remove any legacy plaintext entry
        return true;
    }
    return false;
#else
    settings.setValue(key, value);
    return true;
#endif
}

QString SecureStorage::loadSecret(const QString &key, const QString &defaultValue)
{
    QSettings settings;
    const QString encryptedKey = QStringLiteral("encrypted_") + key;

#ifdef Q_OS_WIN
    if (settings.contains(encryptedKey)) {
        QByteArray encryptedBytes = QByteArray::fromBase64(settings.value(encryptedKey).toString().toLatin1());
        if (!encryptedBytes.isEmpty()) {
            DATA_BLOB inputBlob;
            inputBlob.pbData = reinterpret_cast<BYTE *>(encryptedBytes.data());
            inputBlob.cbData = static_cast<DWORD>(encryptedBytes.size());

            DATA_BLOB outputBlob{};
            if (CryptUnprotectData(&inputBlob, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &outputBlob)) {
                QByteArray plainBytes(reinterpret_cast<const char *>(outputBlob.pbData), static_cast<int>(outputBlob.cbData));
                LocalFree(outputBlob.pbData);
                return QString::fromUtf8(plainBytes);
            }
        }
    }

    // Migrate legacy plaintext key if present
    if (settings.contains(key)) {
        QString legacyValue = settings.value(key, defaultValue).toString();
        if (!legacyValue.isEmpty()) {
            saveSecret(key, legacyValue);
        }
        return legacyValue;
    }
    return defaultValue;
#else
    return settings.value(key, defaultValue).toString();
#endif
}
