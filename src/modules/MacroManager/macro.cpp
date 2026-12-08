#include "MacroManager/macro.h"
#include "Actions/action.h"
#include "Actions/delayaction.h"
#include "Actions/ifapprunningaction.h"
#include "Actions/loopaction.h"
#include <QJsonArray>
#include <QTimer>

Macro::Macro(QObject *parent)
    : QObject{parent}
{}

void Macro::addAction(QSharedPointer<Action> action) {
    actions.append(action);
}

void Macro::execute() {
    if (m_isExecuting) {
        return;
    }
    m_isExecuting = true;
    executeActionList(actions, 0, [this]() {
        m_isExecuting = false;
        emit executed();
    });
}

void Macro::executeActionList(const QList<QSharedPointer<Action>> &list, int index, std::function<void()> onDone) {
    while (index < list.size()) {
        const auto &action = list.at(index);
        if (!action) {
            ++index;
            continue;
        }

        if (auto delayAction = qSharedPointerDynamicCast<DelayAction>(action)) {
            int delayMs = qMax(0, delayAction->getDelayMs());
            QTimer::singleShot(delayMs, this, [this, list, index, onDone]() {
                executeActionList(list, index + 1, onDone);
            });
            return;
        }

        if (auto ifAction = qSharedPointerDynamicCast<IfAppRunningAction>(action)) {
            const bool running = ifAction->isTargetAppRunning();
            const QList<QSharedPointer<Action>> branch = running ? ifAction->getThenActions() : ifAction->getElseActions();
            executeActionList(branch, 0, [this, list, index, onDone]() {
                executeActionList(list, index + 1, onDone);
            });
            return;
        }

        if (auto loopAction = qSharedPointerDynamicCast<LoopAction>(action)) {
            const int count = qBound(1, loopAction->getCount(), 1000);
            const QList<QSharedPointer<Action>> subActions = loopAction->getActions();
            executeLoopIterations(subActions, count, [this, list, index, onDone]() {
                executeActionList(list, index + 1, onDone);
            });
            return;
        }

        action->execute();
        ++index;
    }

    if (onDone) {
        onDone();
    }
}

void Macro::executeLoopIterations(const QList<QSharedPointer<Action>> &list, int remaining, std::function<void()> onDone) {
    if (remaining <= 0 || list.isEmpty()) {
        if (onDone) {
            onDone();
        }
        return;
    }

    executeActionList(list, 0, [this, list, remaining, onDone]() {
        // Yield to event loop between iterations to keep UI responsive
        QTimer::singleShot(0, this, [this, list, remaining, onDone]() {
            executeLoopIterations(list, remaining - 1, onDone);
        });
    });
}

void Macro::removeAction(QSharedPointer<Action> action)
{
    actions.removeOne(action);
}

QJsonObject Macro::toJson() const
{
    QJsonObject macroObj;
    macroObj["name"] = name;
    macroObj["shortcut"] = shortcut;

    // Create a JSON array to hold all the actions
    QJsonArray actionsArray;
    for (const QSharedPointer<Action>& action : actions) {
        actionsArray.append(action->toJson());
    }

    macroObj["actions"] = actionsArray;
    return macroObj;
}
