#ifndef RUNSCRIPTACTION_H
#define RUNSCRIPTACTION_H

#include "action.h"
#include <QString>

class RunScriptAction : public Action
{
public:
    // language: "powershell" or "python"
    explicit RunScriptAction(const QString &language = QStringLiteral("powershell"),
                             const QString &script = QString(),
                             bool runSilently = true,
                             bool copyOutputToClipboard = false);

    void execute() override;
    QString description() const override;
    QJsonObject toJson() const override;

    QString getLanguage() const { return m_language; }
    void setLanguage(const QString &lang) { m_language = lang.toLower(); }

    QString getScript() const { return m_script; }
    void setScript(const QString &script) { m_script = script; }

    bool getRunSilently() const { return m_runSilently; }
    void setRunSilently(bool silently) { m_runSilently = silently; }

    bool getCopyOutputToClipboard() const { return m_copyOutputToClipboard; }
    void setCopyOutputToClipboard(bool copy) { m_copyOutputToClipboard = copy; }

private:
    QString m_language;
    QString m_script;
    bool m_runSilently;
    bool m_copyOutputToClipboard;
};

#endif // RUNSCRIPTACTION_H
