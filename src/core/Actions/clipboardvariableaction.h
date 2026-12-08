#ifndef CLIPBOARDVARIABLEACTION_H
#define CLIPBOARDVARIABLEACTION_H

#include "action.h"
#include <QString>

class ClipboardVariableAction : public Action
{
public:
    // mode: "type", "set", "append"
    explicit ClipboardVariableAction(const QString &mode = QStringLiteral("type"),
                                     const QString &value = QStringLiteral("{{clipboard}}"));

    void execute() override;
    QString description() const override;
    QJsonObject toJson() const override;

    QString getMode() const { return m_mode; }
    void setMode(const QString &mode) { m_mode = mode; }

    QString getValue() const { return m_value; }
    void setValue(const QString &value) { m_value = value; }

private:
    QString m_mode;
    QString m_value;
};

#endif // CLIPBOARDVARIABLEACTION_H
