#include "runscriptaction.h"
#include "macrovariables.h"
#include <QClipboard>
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include <QUuid>

RunScriptAction::RunScriptAction(const QString &language,
                                 const QString &script,
                                 bool runSilently,
                                 bool copyOutputToClipboard)
    : m_language(language.isEmpty() ? QStringLiteral("powershell") : language.toLower())
    , m_script(script)
    , m_runSilently(runSilently)
    , m_copyOutputToClipboard(copyOutputToClipboard)
{
}

void RunScriptAction::execute()
{
    if (m_script.trimmed().isEmpty()) {
        return;
    }

    const QString expandedScript = MacroVariables::expand(m_script);
    const bool isPython = (m_language == QLatin1String("python") || m_language == QLatin1String("py"));
    const QString ext = isPython ? QStringLiteral(".py") : QStringLiteral(".ps1");

    const QString tempDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    const QString scriptPath = QDir(tempDir).filePath(
        QStringLiteral("wc_script_%1%2").arg(QUuid::createUuid().toString(QUuid::Id128), ext));

    QFile file(scriptPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "RunScriptAction: Failed to write temp script:" << scriptPath;
        return;
    }
    file.write(expandedScript.toUtf8());
    file.close();

    QString program;
    QStringList args;
    if (isPython) {
        program = QStringLiteral("python");
        args << scriptPath;
    } else {
        program = QStringLiteral("powershell.exe");
        args << QStringLiteral("-NoProfile")
             << QStringLiteral("-ExecutionPolicy") << QStringLiteral("Bypass")
             << QStringLiteral("-File") << scriptPath;
    }

    if (!m_runSilently && !m_copyOutputToClipboard) {
        QStringList cmdArgs;
        cmdArgs << QStringLiteral("/c") << QStringLiteral("start") << QStringLiteral("cmd.exe") << QStringLiteral("/k") << program;
        cmdArgs.append(args);
        QProcess::startDetached(QStringLiteral("cmd.exe"), cmdArgs);
        return;
    }

    QProcess *proc = new QProcess();
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("COMPANION_CLIPBOARD"), MacroVariables::currentClipboardText());
    proc->setProcessEnvironment(env);

    const bool copyOut = m_copyOutputToClipboard;
    QObject::connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                     [proc, scriptPath, copyOut](int exitCode, QProcess::ExitStatus status) {
        Q_UNUSED(status);
        const QString stdoutText = QString::fromUtf8(proc->readAllStandardOutput()).trimmed();
        const QString stderrText = QString::fromUtf8(proc->readAllStandardError()).trimmed();
        if (!stderrText.isEmpty()) {
            qWarning() << "RunScriptAction stderr:" << stderrText;
        }
        qDebug() << "RunScriptAction finished with exitCode" << exitCode;
        if (copyOut && !stdoutText.isEmpty()) {
            if (QClipboard *cb = QGuiApplication::clipboard()) {
                cb->setText(stdoutText);
            }
        }
        QFile::remove(scriptPath);
        proc->deleteLater();
    });

    QObject::connect(proc, &QProcess::errorOccurred, [proc, scriptPath](QProcess::ProcessError err) {
        qWarning() << "RunScriptAction failed to start:" << err << proc->errorString();
        QFile::remove(scriptPath);
        proc->deleteLater();
    });

    proc->start(program, args);
}

QString RunScriptAction::description() const
{
    const QString label = (m_language == QLatin1String("python") || m_language == QLatin1String("py"))
                              ? QStringLiteral("Python")
                              : QStringLiteral("PowerShell");
    QString preview = m_script.simplified();
    if (preview.length() > 45) {
        preview = preview.left(45) + QStringLiteral("...");
    }
    return QStringLiteral("Run %1: %2").arg(label, preview);
}

QJsonObject RunScriptAction::toJson() const
{
    QJsonObject obj;
    obj[QStringLiteral("type")] = QStringLiteral("RunScriptAction");
    obj[QStringLiteral("language")] = m_language;
    obj[QStringLiteral("script")] = m_script;
    obj[QStringLiteral("runSilently")] = m_runSilently;
    obj[QStringLiteral("copyOutputToClipboard")] = m_copyOutputToClipboard;
    return obj;
}
