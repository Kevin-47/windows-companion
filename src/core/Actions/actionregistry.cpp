#include "actionregistry.h"
#include "openappaction.h"
#include "openurlaction.h"
#include "runcommandaction.h"
#include "delayaction.h"
#include "openfolderaction.h"
#include "openvscodefolderaction.h"
#include "typekeystrokeaction.h"
#include "ifapprunningaction.h"
#include "loopaction.h"
#include "clipboardvariableaction.h"
#include "runscriptaction.h"
#include <QJsonArray>

namespace {
QList<QSharedPointer<Action>> parseActionArray(const QJsonArray &arr)
{
    QList<QSharedPointer<Action>> list;
    for (const QJsonValue &val : arr) {
        if (!val.isObject()) continue;
        const QJsonObject obj = val.toObject();
        const QString type = obj[QStringLiteral("type")].toString();
        auto act = ActionRegistry::instance()->createAction(type, obj);
        if (act) {
            list.append(act);
        }
    }
    return list;
}
}

ActionRegistry* ActionRegistry::s_instance = nullptr;

ActionRegistry* ActionRegistry::instance()
{
    if (!s_instance) {
        s_instance = new ActionRegistry();
    }
    return s_instance;
}

void ActionRegistry::registerDefaultActions()
{
    ActionRegistry* reg = ActionRegistry::instance();

    reg->registerAction("Open App", 
                        "Launch an application (.exe) or file. Use full absolute paths.",
                        "// For 'Open App', provide 'path' (absolute path to executable or file). Example: 'C:\\\\Program Files\\\\Google\\\\Chrome\\\\Application\\\\chrome.exe'",
                        [](const QJsonObject& obj) { return QSharedPointer<OpenAppAction>::create(obj["path"].toString()); });

    reg->registerAction("Open URL", 
                        "Open a website URL in the default browser.",
                        "// For 'Open URL', provide 'url' (e.g. 'https://youtube.com' or 'https://codeforces.com/contests').",
                        [](const QJsonObject& obj) { return QSharedPointer<OpenURLAction>::create(obj["url"].toString()); });

    reg->registerAction("Run Command", 
                        "Run a command in CMD/Powershell.",
                        "// For 'Run Command', provide 'command' (cmd/powershell command).",
                        [](const QJsonObject& obj) { return QSharedPointer<RunCommandAction>::create(obj["command"].toString()); });

    reg->registerAction("Delay", 
                        "Pause macro execution for a specified number of milliseconds.",
                        "// For 'Delay', provide 'delayMs' (integer milliseconds, e.g. 500).",
                        [](const QJsonObject& obj) { return QSharedPointer<DelayAction>::create(obj["delayMs"].toInt(500)); });

    reg->registerAction("Open Folder", 
                        "Open a folder directory in Windows Explorer.",
                        "// For 'Open Folder', provide 'path' (absolute directory path).",
                        [](const QJsonObject& obj) { return QSharedPointer<OpenFolderAction>::create(obj["path"].toString()); });

    reg->registerAction("Open Folder in VS Code", 
                        "Open a directory directly in Visual Studio Code.",
                        "// For 'Open Folder in VS Code', provide 'path' (absolute directory path).",
                        [](const QJsonObject& obj) { return QSharedPointer<OpenVSCodeFolderAction>::create(obj["path"].toString()); });

    reg->registerAction("Type Keystroke", 
                        "Simulate typing text keystrokes.",
                        "// For 'Type Keystroke', provide 'text' (string to type; supports {{clipboard}}, {{date}}, {{time}}).",
                        [](const QJsonObject& obj) { return QSharedPointer<TypeKeystrokeAction>::create(obj["text"].toString()); });

    reg->registerAction("If App Running",
                        "Conditionally execute actions if a process (e.g. chrome.exe) is currently running.",
                        "// For 'If App Running', provide 'processName' (e.g. 'chrome.exe'), 'thenActions' (array of actions), and optional 'elseActions' (array of actions).",
                        [](const QJsonObject& obj) {
                            return QSharedPointer<IfAppRunningAction>::create(
                                obj["processName"].toString(),
                                parseActionArray(obj["thenActions"].toArray()),
                                parseActionArray(obj["elseActions"].toArray()));
                        });

    reg->registerAction("Loop",
                        "Repeat a nested list of actions N times.",
                        "// For 'Loop', provide 'count' (integer 1..1000) and 'actions' (array of nested actions).",
                        [](const QJsonObject& obj) {
                            return QSharedPointer<LoopAction>::create(
                                obj["count"].toInt(2),
                                parseActionArray(obj["actions"].toArray()));
                        });

    reg->registerAction("Clipboard Variable",
                        "Type, set, or append using {{clipboard}}, {{date}}, {{time}} template variables.",
                        "// For 'Clipboard Variable', provide 'mode' ('type', 'set', or 'append') and 'value' (string with {{clipboard}}).",
                        [](const QJsonObject& obj) {
                            return QSharedPointer<ClipboardVariableAction>::create(
                                obj["mode"].toString("type"),
                                obj["value"].toString("{{clipboard}}"));
                        });

    reg->registerAction("Run Script",
                        "Execute a PowerShell or Python script, optionally copying stdout to the clipboard.",
                        "// For 'Run Script', provide 'language' ('powershell' or 'python'), 'script' (code string), optional 'runSilently' (bool), and 'copyOutputToClipboard' (bool).",
                        [](const QJsonObject& obj) {
                            return QSharedPointer<RunScriptAction>::create(
                                obj["language"].toString("powershell"),
                                obj["script"].toString(),
                                obj.contains("runSilently") ? obj["runSilently"].toBool(true) : true,
                                obj["copyOutputToClipboard"].toBool(false));
                        });

    // Register legacy/serialized JSON type aliases for unified deserialization
    reg->registerAlias("OpenAppAction", "Open App");
    reg->registerAlias("OpenURLAction", "Open URL");
    reg->registerAlias("RunCommandAction", "Run Command");
    reg->registerAlias("DelayAction", "Delay");
    reg->registerAlias("OpenFolderAction", "Open Folder");
    reg->registerAlias("OpenVSCodeFolderAction", "Open Folder in VS Code");
    reg->registerAlias("TypeKeystrokeAction", "Type Keystroke");
    reg->registerAlias("IfAppRunningAction", "If App Running");
    reg->registerAlias("LoopAction", "Loop");
    reg->registerAlias("ClipboardVariableAction", "Clipboard Variable");
    reg->registerAlias("RunScriptAction", "Run Script");
}

ActionRegistry::ActionRegistry()
{
}

ActionRegistry::~ActionRegistry()
{
}

void ActionRegistry::registerAction(const QString& typeName, 
                                    const QString& description,
                                    const QString& jsonSchema,
                                    std::function<QSharedPointer<Action>(const QJsonObject&)> factory)
{
    ActionInfo info;
    info.name = typeName;
    info.description = description;
    info.jsonSchema = jsonSchema;
    info.factory = factory;
    m_actions.insert(typeName, info);
}

void ActionRegistry::registerAlias(const QString& alias, const QString& targetTypeName)
{
    m_aliases.insert(alias, targetTypeName);
}

QSharedPointer<Action> ActionRegistry::createAction(const QString& typeName, const QJsonObject& jsonObj) const
{
    const QString resolvedType = m_aliases.value(typeName, typeName);
    if (m_actions.contains(resolvedType)) {
        return m_actions.value(resolvedType).factory(jsonObj);
    }
    return nullptr;
}

QMap<QString, ActionInfo> ActionRegistry::getRegisteredActions() const
{
    return m_actions;
}
