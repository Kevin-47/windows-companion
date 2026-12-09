#include "macrorecorder.h"
#include "Actions/typekeystrokeaction.h"
#include "Actions/delayaction.h"
#include "Actions/openappaction.h"
#include <QCoreApplication>
#include <QDebug>
#include <QFileInfo>
#include <QMetaObject>
#include <functional>

#ifdef Q_OS_WIN
#include <windows.h>
static MacroRecorder *g_macroRecorderInstance = nullptr;
static std::function<void(quint32, quint32)> g_macroRecorderDispatch;

static LRESULT CALLBACK macroRecorderKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if (nCode == HC_ACTION && g_macroRecorderInstance && (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN)) {
        const KBDLLHOOKSTRUCT *kb = reinterpret_cast<const KBDLLHOOKSTRUCT *>(lParam);
        if (kb && !(kb->flags & LLKHF_INJECTED)) {
            const quint32 vk = kb->vkCode;
            const quint32 scan = kb->scanCode;
            QMetaObject::invokeMethod(g_macroRecorderInstance, [vk, scan]() {
                if (g_macroRecorderDispatch) {
                    g_macroRecorderDispatch(vk, scan);
                }
            }, Qt::QueuedConnection);
        }
    }
    return CallNextHookEx(nullptr, nCode, wParam, lParam);
}
#endif

MacroRecorder::MacroRecorder(QObject *parent)
    : QObject(parent)
{
    m_appPollTimer = new QTimer(this);
    m_appPollTimer->setInterval(150);
    connect(m_appPollTimer, &QTimer::timeout, this, &MacroRecorder::checkForegroundApp);
}

MacroRecorder::~MacroRecorder()
{
    if (m_recording) {
        stopRecording();
    }
}

void MacroRecorder::startRecording()
{
    if (m_recording) {
        return;
    }

    m_actions.clear();
    m_textBuffer.clear();
    m_lastAppPath = foregroundProcessPath();
    m_elapsedTimer.restart();
    m_recording = true;

#ifdef Q_OS_WIN
    g_macroRecorderInstance = this;
    g_macroRecorderDispatch = [this](quint32 vk, quint32 scan) { handleKeyEvent(vk, scan); };
    m_keyboardHook = SetWindowsHookExW(
        WH_KEYBOARD_LL,
        macroRecorderKeyboardProc,
        GetModuleHandleW(nullptr),
        0);
    if (!m_keyboardHook) {
        qWarning() << "MacroRecorder: Failed to install WH_KEYBOARD_LL hook. Error:" << GetLastError();
    }
#endif

    m_appPollTimer->start();
    emit recordingStarted();
    qDebug() << "MacroRecorder: Recording started.";
}

QList<QSharedPointer<Action>> MacroRecorder::stopRecording()
{
    if (!m_recording) {
        return m_actions;
    }

    m_recording = false;
    m_appPollTimer->stop();

#ifdef Q_OS_WIN
    if (m_keyboardHook) {
        UnhookWindowsHookEx(reinterpret_cast<HHOOK>(m_keyboardHook));
        m_keyboardHook = nullptr;
    }
    if (g_macroRecorderInstance == this) {
        g_macroRecorderInstance = nullptr;
        g_macroRecorderDispatch = nullptr;
    }
#endif

    flushTextBuffer();
    emit recordingStopped(m_actions.size());
    qDebug() << "MacroRecorder: Recording stopped with" << m_actions.size() << "actions.";
    return m_actions;
}

void MacroRecorder::flushTextBuffer()
{
    if (m_textBuffer.isEmpty()) {
        return;
    }
    auto action = QSharedPointer<TypeKeystrokeAction>::create(m_textBuffer);
    m_actions.append(action);
    emit actionRecorded(action);
    m_textBuffer.clear();
}

void MacroRecorder::recordDelayIfNeeded()
{
    const qint64 elapsed = m_elapsedTimer.restart();
    // Ignore tiny inter-keystroke pauses; record deliberate pauses >= 450ms (capped at 30s)
    if (elapsed >= 450) {
        flushTextBuffer();
        const int delayMs = static_cast<int>(qMin<qint64>(elapsed, 30000));
        auto delay = QSharedPointer<DelayAction>::create(delayMs);
        m_actions.append(delay);
        emit actionRecorded(delay);
    }
}

QString MacroRecorder::foregroundProcessPath() const
{
#ifdef Q_OS_WIN
    HWND hwnd = GetForegroundWindow();
    if (!hwnd) {
        return QString();
    }
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid == 0 || pid == GetCurrentProcessId()) {
        return QString();
    }

    HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!proc) {
        return QString();
    }

    wchar_t buffer[MAX_PATH] = {};
    DWORD size = MAX_PATH;
    QString exePath;
    if (QueryFullProcessImageNameW(proc, 0, buffer, &size)) {
        exePath = QString::fromWCharArray(buffer, static_cast<int>(size));
    }
    CloseHandle(proc);
    return exePath;
#else
    return QString();
#endif
}

void MacroRecorder::checkForegroundApp()
{
    if (!m_recording) {
        return;
    }

    const QString currentApp = foregroundProcessPath();
    if (!currentApp.isEmpty() && currentApp.compare(m_lastAppPath, Qt::CaseInsensitive) != 0) {
        flushTextBuffer();
        recordDelayIfNeeded();
        m_lastAppPath = currentApp;

        auto appAction = QSharedPointer<OpenAppAction>::create(currentApp);
        m_actions.append(appAction);
        emit actionRecorded(appAction);
        m_elapsedTimer.restart();
    }
}

void MacroRecorder::handleKeyEvent(quint32 vkCode, quint32 scanCode)
{
    if (!m_recording) {
        return;
    }

#ifdef Q_OS_WIN
    // Ignore keystrokes when our own app is in the foreground (e.g. clicking Stop)
    HWND hwnd = GetForegroundWindow();
    DWORD pid = 0;
    if (hwnd) {
        GetWindowThreadProcessId(hwnd, &pid);
    }
    if (pid == GetCurrentProcessId()) {
        return;
    }

    // Skip pure modifier keys
    if (vkCode == VK_SHIFT || vkCode == VK_LSHIFT || vkCode == VK_RSHIFT ||
        vkCode == VK_CONTROL || vkCode == VK_LCONTROL || vkCode == VK_RCONTROL ||
        vkCode == VK_MENU || vkCode == VK_LMENU || vkCode == VK_RMENU ||
        vkCode == VK_LWIN || vkCode == VK_RWIN) {
        return;
    }

    recordDelayIfNeeded();

    BYTE keyState[256] = {};
    if (!GetKeyboardState(keyState)) {
        return;
    }

    // Ensure shift/caps state reflects async hardware state
    keyState[VK_SHIFT] = static_cast<BYTE>((GetAsyncKeyState(VK_SHIFT) & 0x8000) ? 0x80 : 0);
    keyState[VK_CONTROL] = static_cast<BYTE>((GetAsyncKeyState(VK_CONTROL) & 0x8000) ? 0x80 : 0);
    keyState[VK_MENU] = static_cast<BYTE>((GetAsyncKeyState(VK_MENU) & 0x8000) ? 0x80 : 0);
    keyState[VK_CAPITAL] = static_cast<BYTE>((GetKeyState(VK_CAPITAL) & 0x0001) ? 0x01 : 0);

    // Don't record Ctrl/Alt shortcut combos as plain characters
    if ((keyState[VK_CONTROL] & 0x80) || (keyState[VK_MENU] & 0x80)) {
        return;
    }

    wchar_t unicodeChars[8] = {};
    int count = ToUnicode(vkCode, scanCode, keyState, unicodeChars, 8, 0);
    if (count > 0) {
        QString ch = QString::fromWCharArray(unicodeChars, count);
        if (vkCode == VK_RETURN) {
            ch = QStringLiteral("\r");
        } else if (vkCode == VK_TAB) {
            ch = QStringLiteral("\t");
        } else if (vkCode == VK_BACK) {
            if (!m_textBuffer.isEmpty()) {
                m_textBuffer.chop(1);
            }
            return;
        }
        m_textBuffer.append(ch);
    }
#else
    Q_UNUSED(vkCode);
    Q_UNUSED(scanCode);
#endif
}
