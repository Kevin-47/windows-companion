#ifndef LOOPACTION_H
#define LOOPACTION_H

#include "action.h"
#include <QList>
#include <QSharedPointer>

class LoopAction : public Action
{
public:
    explicit LoopAction(int count = 1,
                        const QList<QSharedPointer<Action>> &actions = {});

    void execute() override;
    QString description() const override;
    QJsonObject toJson() const override;

    int getCount() const { return m_count; }
    void setCount(int count) { m_count = qBound(1, count, 1000); }

    QList<QSharedPointer<Action>> getActions() const { return m_actions; }
    void setActions(const QList<QSharedPointer<Action>> &actions) { m_actions = actions; }

private:
    int m_count;
    QList<QSharedPointer<Action>> m_actions;
};

#endif // LOOPACTION_H
