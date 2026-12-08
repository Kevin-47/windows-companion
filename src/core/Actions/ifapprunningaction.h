#ifndef IFAPPRUNNINGACTION_H
#define IFAPPRUNNINGACTION_H

#include "action.h"
#include <QList>
#include <QSharedPointer>
#include <QString>

class IfAppRunningAction : public Action
{
public:
    explicit IfAppRunningAction(const QString &processName,
                                const QList<QSharedPointer<Action>> &thenActions = {},
                                const QList<QSharedPointer<Action>> &elseActions = {});

    void execute() override;
    QString description() const override;
    QJsonObject toJson() const override;

    bool isTargetAppRunning() const;

    QString getProcessName() const { return m_processName; }
    void setProcessName(const QString &name) { m_processName = name; }

    QList<QSharedPointer<Action>> getThenActions() const { return m_thenActions; }
    void setThenActions(const QList<QSharedPointer<Action>> &actions) { m_thenActions = actions; }

    QList<QSharedPointer<Action>> getElseActions() const { return m_elseActions; }
    void setElseActions(const QList<QSharedPointer<Action>> &actions) { m_elseActions = actions; }

private:
    QString m_processName;
    QList<QSharedPointer<Action>> m_thenActions;
    QList<QSharedPointer<Action>> m_elseActions;
};

#endif // IFAPPRUNNINGACTION_H
