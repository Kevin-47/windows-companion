// Author: kevingeorge
#ifndef SECURESTORAGE_H
#define SECURESTORAGE_H

#include <QString>

class SecureStorage
{
public:
    static bool saveSecret(const QString &key, const QString &value);
    static QString loadSecret(const QString &key, const QString &defaultValue = QString());
};

#endif // SECURESTORAGE_H
