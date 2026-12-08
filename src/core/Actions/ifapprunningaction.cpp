#include "ifapprunningaction.h"
#include <QDebug>
#include <QFileInfo>
#include <QJsonArray>

#ifdef Q_OS_WIN
#include <windows.h>
#include <tlhelp32.h>
#endif

IfAppRunningAction::IfAppRunningAction(const QString &processName,
                                       const QList<QSharedPointer<Action>> &thenActions,
                                       const QList<QSharedPointer<Action>> &elseActions)
    : m_processName(processName.trimmed())
    , m_thenActions(thenActions)
    , m_elseActions(elseActions)
{
}

bool IfAppRunningAction::isTargetAppRunning() const
{
    if (m_processName.isEmpty()) {
        return false;
    }

    QString target = QFileInfo(m_processName).fileName().toLower();
    if (!target.endsWith(QLatin1String(".exe"))) {
        target += QLatin1String(".exe");
    }

#ifdef Q_OS_WIN
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return false;
    }

    PROCESSENTRY32W pe;
    pe.dwSize = sizeof(PROCESSENTRY32W);

    bool found = false;
    if (Process32FirstW(snapshot, &pe)) {
        do {
            const QString exeName = QString::fromWCharArray(pe.szExeFile).toLower();
            if (exeName == target) {
                found = true;
                break;
            }
        } while (Process32NextW(snapshot, &pe));
    }

    CloseHandle(snapshot);
    return found;
#else
    return false;
#endif
}

void IfAppRunningAction::execute()
{
    const bool running = isTargetAppRunning();
    const auto &branch = running ? m_thenActions : m_elseActions;
    qDebug() << "IfAppRunningAction:" << m_processName << "running =" << running
             << "-> executing" << branch.size() << "actions.";
    for (const auto &act : branch) {
        if (act) {
            act->execute();
        }
    }
}

QString IfAppRunningAction::description() const
{
    return QStringLiteral("If App Running (%1): %2 then / %3 else")
        .arg(m_processName)
        .arg(m_thenActions.size())
        .arg(m_elseActions.size());
}

QJsonObject IfAppRunningAction::toJson() const
{
    QJsonObject obj;
    obj[QStringLiteral("type")] = QStringLiteral("IfAppRunningAction");
    obj[QStringLiteral("processName")] = m_processName;

    QJsonArray thenArr;
    for (const auto &act : m_thenActions) {
        if (act) thenArr.append(act->toJson());
    }
    obj[QStringLiteral("thenActions")] = thenArr;

    QJsonArray elseArr;
    for (const auto &act : m_elseActions) {
        if (act) elseArr.append(act->toJson());
    }
    obj[QStringLiteral("elseActions")] = elseArr;

    return obj;
}
