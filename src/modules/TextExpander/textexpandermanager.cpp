#include "textexpandermanager.h"
#include "Actions/macrovariables.h"
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaObject>
#include <QSettings>
#include <QStandardPaths>
#include <QUuid>
#include <functional>
#include <vector>

#ifdef Q_OS_WIN
#include <windows.h>
static TextExpanderManager *g_textExpanderInstance = nullptr;
static std::function<void(quint32, quint32)> g_textExpanderDispatch;

static LRESULT CALLBACK textExpanderKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if (nCode == HC_ACTION && g_textExpanderInstance && (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN)) {
        const KBDLLHOOKSTRUCT *kb = reinterpret_cast<const KBDLLHOOKSTRUCT *>(lParam);
        if (kb && !(kb->flags & LLKHF_INJECTED)) {
            const quint32 vk = kb->vkCode;
            const quint32 scan = kb->scanCode;
            QMetaObject::invokeMethod(g_textExpanderInstance, [vk, scan]() {
                if (g_textExpanderDispatch) {
                    g_textExpanderDispatch(vk, scan);
                }
            }, Qt::QueuedConnection);
        }
    }
    return CallNextHookEx(nullptr, nCode, wParam, lParam);
}
#endif

TextExpanderManager::TextExpanderManager(QObject *parent)
    : QObject(parent)
{
    QSettings settings;
    m_enabled = settings.value(QStringLiteral("textExpanderEnabled"), true).toBool();

    loadSnippets();
    if (m_enabled) {
        installHook();
    }
}

TextExpanderManager::~TextExpanderManager()
{
    uninstallHook();
}

QString TextExpanderManager::snippetsFilePath() const
{
    const QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir dir(path);
    if (!dir.exists()) {
        dir.mkpath(QStringLiteral("."));
    }
    return path + QStringLiteral("/snippets.json");
}

void TextExpanderManager::loadSnippets()
{
    QFile file(snippetsFilePath());
    if (!file.open(QIODevice::ReadOnly)) {
        m_snippets = {
            {QUuid::createUuid().toString(QUuid::Id128), QStringLiteral(";date"), QStringLiteral("{{date}}"), true},
            {QUuid::createUuid().toString(QUuid::Id128), QStringLiteral(";time"), QStringLiteral("{{time}}"), true},
            {QUuid::createUuid().toString(QUuid::Id128), QStringLiteral(";clip"), QStringLiteral("{{clipboard}}"), true},
            {QUuid::createUuid().toString(QUuid::Id128), QStringLiteral(";sig"), QStringLiteral("Best regards,\nSent via windows-companion"), true}
        };
        saveSnippets();
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject()) {
        return;
    }

    m_snippets.clear();
    const QJsonArray arr = doc.object().value(QStringLiteral("snippets")).toArray();
    for (const QJsonValue &val : arr) {
        if (!val.isObject()) continue;
        const QJsonObject obj = val.toObject();
        TextSnippet s;
        s.id = obj.value(QStringLiteral("id")).toString(QUuid::createUuid().toString(QUuid::Id128));
        s.trigger = obj.value(QStringLiteral("trigger")).toString();
        s.replacement = obj.value(QStringLiteral("replacement")).toString();
        s.enabled = obj.value(QStringLiteral("enabled")).toBool(true);
        if (!s.trigger.isEmpty()) {
            m_snippets.append(s);
        }
    }
}

void TextExpanderManager::saveSnippets() const
{
    QJsonArray arr;
    for (const TextSnippet &s : m_snippets) {
        QJsonObject obj;
        obj[QStringLiteral("id")] = s.id;
        obj[QStringLiteral("trigger")] = s.trigger;
        obj[QStringLiteral("replacement")] = s.replacement;
        obj[QStringLiteral("enabled")] = s.enabled;
        arr.append(obj);
    }

    QJsonObject root;
    root[QStringLiteral("snippets")] = arr;

    QFile file(snippetsFilePath());
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(root).toJson());
    }
}

void TextExpanderManager::setEnabled(bool enabled)
{
    if (m_enabled == enabled) {
        return;
    }
    m_enabled = enabled;

    QSettings settings;
    settings.setValue(QStringLiteral("textExpanderEnabled"), m_enabled);

    if (m_enabled) {
        installHook();
    } else {
        uninstallHook();
    }
    emit enabledChanged(m_enabled);
}

void TextExpanderManager::addOrUpdateSnippet(const TextSnippet &snippet)
{
    TextSnippet updated = snippet;
    if (updated.id.isEmpty()) {
        updated.id = QUuid::createUuid().toString(QUuid::Id128);
    }

    bool replaced = false;
    for (int i = 0; i < m_snippets.size(); ++i) {
        if (m_snippets[i].id == updated.id) {
            m_snippets[i] = updated;
            replaced = true;
            break;
        }
    }
    if (!replaced) {
        m_snippets.append(updated);
    }

    saveSnippets();
    emit snippetsChanged();
}

void TextExpanderManager::removeSnippet(const QString &id)
{
    for (int i = 0; i < m_snippets.size(); ++i) {
        if (m_snippets[i].id == id) {
            m_snippets.removeAt(i);
            saveSnippets();
            emit snippetsChanged();
            return;
        }
    }
}

void TextExpanderManager::installHook()
{
#ifdef Q_OS_WIN
    if (m_keyboardHook) {
        return;
    }
    g_textExpanderInstance = this;
    g_textExpanderDispatch = [this](quint32 vk, quint32 scan) { handleKeyEvent(vk, scan); };
    m_keyboardHook = SetWindowsHookExW(
        WH_KEYBOARD_LL,
        textExpanderKeyboardProc,
        GetModuleHandleW(nullptr),
        0);
    if (!m_keyboardHook) {
        qWarning() << "TextExpanderManager: Failed to install WH_KEYBOARD_LL hook. Error:" << GetLastError();
    }
#endif
}

void TextExpanderManager::uninstallHook()
{
#ifdef Q_OS_WIN
    if (m_keyboardHook) {
        UnhookWindowsHookEx(reinterpret_cast<HHOOK>(m_keyboardHook));
        m_keyboardHook = nullptr;
    }
    if (g_textExpanderInstance == this) {
        g_textExpanderInstance = nullptr;
        g_textExpanderDispatch = nullptr;
    }
#endif
    m_buffer.clear();
}

void TextExpanderManager::handleKeyEvent(quint32 vkCode, quint32 scanCode)
{
    if (!m_enabled || m_isExpanding) {
        return;
    }

#ifdef Q_OS_WIN
    HWND fg = GetForegroundWindow();
    const quintptr fgVal = reinterpret_cast<quintptr>(fg);
    if (fgVal != m_lastForegroundHwnd) {
        m_lastForegroundHwnd = fgVal;
        m_buffer.clear();
    }

    // Don't expand inside windows-companion itself so editing triggers doesn't self-expand
    DWORD pid = 0;
    if (fg) {
        GetWindowThreadProcessId(fg, &pid);
    }
    if (pid == GetCurrentProcessId()) {
        return;
    }

    if (vkCode == VK_SHIFT || vkCode == VK_LSHIFT || vkCode == VK_RSHIFT ||
        vkCode == VK_CONTROL || vkCode == VK_LCONTROL || vkCode == VK_RCONTROL ||
        vkCode == VK_MENU || vkCode == VK_LMENU || vkCode == VK_RMENU ||
        vkCode == VK_LWIN || vkCode == VK_RWIN) {
        return;
    }

    if (vkCode == VK_RETURN || vkCode == VK_TAB || vkCode == VK_ESCAPE ||
        vkCode == VK_LEFT || vkCode == VK_RIGHT || vkCode == VK_UP || vkCode == VK_DOWN ||
        vkCode == VK_HOME || vkCode == VK_END) {
        m_buffer.clear();
        return;
    }

    if (vkCode == VK_BACK) {
        if (!m_buffer.isEmpty()) {
            m_buffer.chop(1);
        }
        return;
    }

    BYTE keyState[256] = {};
    if (!GetKeyboardState(keyState)) {
        return;
    }
    keyState[VK_SHIFT] = static_cast<BYTE>((GetAsyncKeyState(VK_SHIFT) & 0x8000) ? 0x80 : 0);
    keyState[VK_CONTROL] = static_cast<BYTE>((GetAsyncKeyState(VK_CONTROL) & 0x8000) ? 0x80 : 0);
    keyState[VK_MENU] = static_cast<BYTE>((GetAsyncKeyState(VK_MENU) & 0x8000) ? 0x80 : 0);
    keyState[VK_CAPITAL] = static_cast<BYTE>((GetKeyState(VK_CAPITAL) & 0x0001) ? 0x01 : 0);

    if ((keyState[VK_CONTROL] & 0x80) || (keyState[VK_MENU] & 0x80)) {
        m_buffer.clear();
        return;
    }

    wchar_t unicodeChars[8] = {};
    const int count = ToUnicode(vkCode, scanCode, keyState, unicodeChars, 8, 0);
    if (count <= 0) {
        return;
    }

    m_buffer.append(QString::fromWCharArray(unicodeChars, count));
    if (m_buffer.length() > 64) {
        m_buffer = m_buffer.right(64);
    }

    for (const TextSnippet &s : m_snippets) {
        if (!s.enabled || s.trigger.isEmpty()) {
            continue;
        }
        if (m_buffer.endsWith(s.trigger)) {
            m_buffer.clear();
            performExpansion(s.trigger, s.replacement);
            break;
        }
    }
#else
    Q_UNUSED(vkCode);
    Q_UNUSED(scanCode);
#endif
}

void TextExpanderManager::performExpansion(const QString &trigger, const QString &replacement)
{
#ifdef Q_OS_WIN
    m_isExpanding = true;

    const QString expanded = MacroVariables::expand(replacement);
    std::vector<INPUT> inputs;
    inputs.reserve(static_cast<size_t>(trigger.length() + expanded.length()) * 2);

    // Erase the typed trigger
    for (int i = 0; i < trigger.length(); ++i) {
        INPUT down = {};
        down.type = INPUT_KEYBOARD;
        down.ki.wVk = VK_BACK;
        INPUT up = down;
        up.ki.dwFlags = KEYEVENTF_KEYUP;
        inputs.push_back(down);
        inputs.push_back(up);
    }

    // Type the expanded replacement
    for (int i = 0; i < expanded.length(); ++i) {
        const QChar ch = expanded.at(i);
        if (ch == QLatin1Char('\r')) {
            continue;
        }
        if (ch == QLatin1Char('\n')) {
            INPUT down = {};
            down.type = INPUT_KEYBOARD;
            down.ki.wVk = VK_RETURN;
            INPUT up = down;
            up.ki.dwFlags = KEYEVENTF_KEYUP;
            inputs.push_back(down);
            inputs.push_back(up);
            continue;
        }
        INPUT down = {};
        down.type = INPUT_KEYBOARD;
        down.ki.wScan = ch.unicode();
        down.ki.dwFlags = KEYEVENTF_UNICODE;
        INPUT up = down;
        up.ki.dwFlags = KEYEVENTF_UNICODE | KEYEVENTF_KEYUP;
        inputs.push_back(down);
        inputs.push_back(up);
    }

    if (!inputs.empty()) {
        SendInput(static_cast<UINT>(inputs.size()), inputs.data(), sizeof(INPUT));
    }

    m_isExpanding = false;
    emit snippetExpanded(trigger);
#else
    Q_UNUSED(trigger);
    Q_UNUSED(replacement);
#endif
}
