#include "MacroManager/macro.h"
#include "Actions/action.h"
#include "Actions/delayaction.h"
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
    executeNextAction(0);
}

void Macro::executeNextAction(int index) {
    while (index < actions.size()) {
        const auto &action = actions.at(index);
        if (auto delayAction = qSharedPointerDynamicCast<DelayAction>(action)) {
            int delayMs = qMax(0, delayAction->getDelayMs());
            QTimer::singleShot(delayMs, this, [this, index]() {
                executeNextAction(index + 1);
            });
            return;
        }
        action->execute();
        ++index;
    }

    m_isExecuting = false;
    emit executed();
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
