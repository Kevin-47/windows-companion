#include "clipboardvariableaction.h"
#include "macrovariables.h"
#include "typekeystrokeaction.h"
#include <QClipboard>
#include <QGuiApplication>
#include <QDebug>

ClipboardVariableAction::ClipboardVariableAction(const QString &mode, const QString &value)
    : m_mode(mode.isEmpty() ? QStringLiteral("type") : mode.toLower())
    , m_value(value.isEmpty() ? QStringLiteral("{{clipboard}}") : value)
{
}

void ClipboardVariableAction::execute()
{
    const QString expanded = MacroVariables::expand(m_value);
    QClipboard *clipboard = QGuiApplication::clipboard();

    if (m_mode == QLatin1String("set")) {
        if (clipboard) {
            clipboard->setText(expanded);
        }
        qDebug() << "ClipboardVariableAction: set clipboard to" << expanded.left(60);
    } else if (m_mode == QLatin1String("append")) {
        if (clipboard) {
            const QString current = clipboard->text();
            clipboard->setText(current + expanded);
        }
        qDebug() << "ClipboardVariableAction: appended to clipboard:" << expanded.left(60);
    } else {
        // Default: "type" — simulate typing the expanded clipboard/template text
        TypeKeystrokeAction typer(expanded);
        typer.execute();
    }
}

QString ClipboardVariableAction::description() const
{
    if (m_mode == QLatin1String("set")) {
        return QStringLiteral("Set Clipboard: %1").arg(m_value);
    }
    if (m_mode == QLatin1String("append")) {
        return QStringLiteral("Append Clipboard: %1").arg(m_value);
    }
    return QStringLiteral("Type Clipboard Variable: %1").arg(m_value);
}

QJsonObject ClipboardVariableAction::toJson() const
{
    QJsonObject obj;
    obj[QStringLiteral("type")] = QStringLiteral("ClipboardVariableAction");
    obj[QStringLiteral("mode")] = m_mode;
    obj[QStringLiteral("value")] = m_value;
    return obj;
}
