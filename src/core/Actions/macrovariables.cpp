#include "macrovariables.h"
#include <QClipboard>
#include <QDateTime>
#include <QGuiApplication>

namespace MacroVariables {

QString currentClipboardText()
{
    if (QClipboard *clipboard = QGuiApplication::clipboard()) {
        return clipboard->text();
    }
    return QString();
}

QString expand(const QString &input)
{
    if (!input.contains(QLatin1String("{{"))) {
        return input;
    }

    QString result = input;
    const QDateTime now = QDateTime::currentDateTime();

    if (result.contains(QLatin1String("{{clipboard}}"))) {
        result.replace(QLatin1String("{{clipboard}}"), currentClipboardText());
    }
    if (result.contains(QLatin1String("{{date}}"))) {
        result.replace(QLatin1String("{{date}}"), now.toString(QStringLiteral("yyyy-MM-dd")));
    }
    if (result.contains(QLatin1String("{{time}}"))) {
        result.replace(QLatin1String("{{time}}"), now.toString(QStringLiteral("HH:mm:ss")));
    }
    if (result.contains(QLatin1String("{{datetime}}"))) {
        result.replace(QLatin1String("{{datetime}}"), now.toString(Qt::ISODate));
    }
    return result;
}

} // namespace MacroVariables
