#include "loopaction.h"
#include <QDebug>
#include <QJsonArray>

LoopAction::LoopAction(int count, const QList<QSharedPointer<Action>> &actions)
    : m_count(qBound(1, count, 1000))
    , m_actions(actions)
{
}

void LoopAction::execute()
{
    qDebug() << "LoopAction: executing" << m_actions.size() << "actions" << m_count << "times.";
    for (int i = 0; i < m_count; ++i) {
        for (const auto &act : m_actions) {
            if (act) {
                act->execute();
            }
        }
    }
}

QString LoopAction::description() const
{
    return QStringLiteral("Loop (%1x): %2 action(s)")
        .arg(m_count)
        .arg(m_actions.size());
}

QJsonObject LoopAction::toJson() const
{
    QJsonObject obj;
    obj[QStringLiteral("type")] = QStringLiteral("LoopAction");
    obj[QStringLiteral("count")] = m_count;

    QJsonArray arr;
    for (const auto &act : m_actions) {
        if (act) arr.append(act->toJson());
    }
    obj[QStringLiteral("actions")] = arr;

    return obj;
}
