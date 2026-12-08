#include "windowmanager.h"
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeySequence>
#include <QSettings>
#include <QStandardPaths>
#include <QUuid>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

WindowManager::WindowManager(QObject *parent)
    : QObject(parent)
{
    loadConfig();
    registerHotkeys();
}

WindowManager::~WindowManager()
{
    clearHotkeys();
}

QString WindowManager::configFilePath() const
{
    const QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir dir(path);
    if (!dir.exists()) {
        dir.mkpath(QStringLiteral("."));
    }
    return path + QStringLiteral("/window_zones.json");
}

void WindowManager::loadDefaultZones()
{
    m_zones.clear();
    m_zones.append({QStringLiteral("left_half"), QStringLiteral("Left Half"), 0.0, 0.0, 0.5, 1.0, QStringLiteral("Ctrl+Alt+Left")});
    m_zones.append({QStringLiteral("right_half"), QStringLiteral("Right Half"), 0.5, 0.0, 0.5, 1.0, QStringLiteral("Ctrl+Alt+Right")});
    m_zones.append({QStringLiteral("top_half"), QStringLiteral("Top Half"), 0.0, 0.0, 1.0, 0.5, QStringLiteral("Ctrl+Alt+Up")});
    m_zones.append({QStringLiteral("bottom_half"), QStringLiteral("Bottom Half"), 0.0, 0.5, 1.0, 0.5, QStringLiteral("Ctrl+Alt+Down")});
    m_zones.append({QStringLiteral("center_70"), QStringLiteral("Center Focus (70%)"), 0.15, 0.10, 0.70, 0.80, QStringLiteral("Ctrl+Alt+C")});
    m_zones.append({QStringLiteral("maximize"), QStringLiteral("Full Work Area"), 0.0, 0.0, 1.0, 1.0, QStringLiteral("Ctrl+Alt+M")});
    m_zones.append({QStringLiteral("top_left"), QStringLiteral("Top-Left Quadrant"), 0.0, 0.0, 0.5, 0.5, QString()});
    m_zones.append({QStringLiteral("top_right"), QStringLiteral("Top-Right Quadrant"), 0.5, 0.0, 0.5, 0.5, QString()});
    m_zones.append({QStringLiteral("bottom_left"), QStringLiteral("Bottom-Left Quadrant"), 0.0, 0.5, 0.5, 0.5, QString()});
    m_zones.append({QStringLiteral("bottom_right"), QStringLiteral("Bottom-Right Quadrant"), 0.5, 0.5, 0.5, 0.5, QString()});
}

void WindowManager::loadConfig()
{
    QFile file(configFilePath());
    if (!file.open(QIODevice::ReadOnly)) {
        loadDefaultZones();
        saveConfig();
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject()) {
        loadDefaultZones();
        return;
    }

    const QJsonObject root = doc.object();
    m_pinShortcut = root.value(QStringLiteral("pinShortcut")).toString(QStringLiteral("Ctrl+Alt+T"));
    m_opacityDownShortcut = root.value(QStringLiteral("opacityDownShortcut")).toString(QStringLiteral("Ctrl+Alt+["));
    m_opacityUpShortcut = root.value(QStringLiteral("opacityUpShortcut")).toString(QStringLiteral("Ctrl+Alt+]"));

    m_zones.clear();
    const QJsonArray arr = root.value(QStringLiteral("zones")).toArray();
    for (const QJsonValue &val : arr) {
        if (!val.isObject()) continue;
        const QJsonObject obj = val.toObject();
        SnapZone z;
        z.id = obj.value(QStringLiteral("id")).toString(QUuid::createUuid().toString(QUuid::Id128));
        z.name = obj.value(QStringLiteral("name")).toString(QStringLiteral("Custom Zone"));
        z.xPct = qBound(0.0, obj.value(QStringLiteral("xPct")).toDouble(0.0), 0.95);
        z.yPct = qBound(0.0, obj.value(QStringLiteral("yPct")).toDouble(0.0), 0.95);
        z.wPct = qBound(0.05, obj.value(QStringLiteral("wPct")).toDouble(0.5), 1.0);
        z.hPct = qBound(0.05, obj.value(QStringLiteral("hPct")).toDouble(1.0), 1.0);
        z.shortcut = obj.value(QStringLiteral("shortcut")).toString();
        m_zones.append(z);
    }

    if (m_zones.isEmpty()) {
        loadDefaultZones();
    }
}

void WindowManager::saveConfig() const
{
    QJsonObject root;
    root[QStringLiteral("pinShortcut")] = m_pinShortcut;
    root[QStringLiteral("opacityDownShortcut")] = m_opacityDownShortcut;
    root[QStringLiteral("opacityUpShortcut")] = m_opacityUpShortcut;

    QJsonArray arr;
    for (const SnapZone &z : m_zones) {
        QJsonObject obj;
        obj[QStringLiteral("id")] = z.id;
        obj[QStringLiteral("name")] = z.name;
        obj[QStringLiteral("xPct")] = z.xPct;
        obj[QStringLiteral("yPct")] = z.yPct;
        obj[QStringLiteral("wPct")] = z.wPct;
        obj[QStringLiteral("hPct")] = z.hPct;
        obj[QStringLiteral("shortcut")] = z.shortcut;
        arr.append(obj);
    }
    root[QStringLiteral("zones")] = arr;

    QFile file(configFilePath());
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(root).toJson());
    }
}

void WindowManager::clearHotkeys()
{
    for (QHotkey *hk : m_zoneHotkeys) {
        delete hk;
    }
    m_zoneHotkeys.clear();

    delete m_pinHotkey;
    m_pinHotkey = nullptr;
    delete m_opacityDownHotkey;
    m_opacityDownHotkey = nullptr;
    delete m_opacityUpHotkey;
    m_opacityUpHotkey = nullptr;
}

void WindowManager::registerHotkeys()
{
    clearHotkeys();

    for (const SnapZone &z : m_zones) {
        if (z.shortcut.trimmed().isEmpty()) {
            continue;
        }
        const QKeySequence seq(z.shortcut);
        if (seq.isEmpty()) {
            continue;
        }
        QHotkey *hk = new QHotkey(seq, true, this);
        const QString zoneId = z.id;
        connect(hk, &QHotkey::activated, this, [this, zoneId]() {
            snapForegroundWindow(zoneId);
        });
        m_zoneHotkeys.append(hk);
    }

    if (!m_pinShortcut.trimmed().isEmpty()) {
        const QKeySequence seq(m_pinShortcut);
        if (!seq.isEmpty()) {
            m_pinHotkey = new QHotkey(seq, true, this);
            connect(m_pinHotkey, &QHotkey::activated, this, &WindowManager::toggleAlwaysOnTopForeground);
        }
    }

    if (!m_opacityDownShortcut.trimmed().isEmpty()) {
        const QKeySequence seq(m_opacityDownShortcut);
        if (!seq.isEmpty()) {
            m_opacityDownHotkey = new QHotkey(seq, true, this);
            connect(m_opacityDownHotkey, &QHotkey::activated, this, [this]() {
                adjustForegroundOpacity(-10);
            });
        }
    }

    if (!m_opacityUpShortcut.trimmed().isEmpty()) {
        const QKeySequence seq(m_opacityUpShortcut);
        if (!seq.isEmpty()) {
            m_opacityUpHotkey = new QHotkey(seq, true, this);
            connect(m_opacityUpHotkey, &QHotkey::activated, this, [this]() {
                adjustForegroundOpacity(10);
            });
        }
    }
}

void WindowManager::addOrUpdateZone(const SnapZone &zone)
{
    SnapZone updated = zone;
    if (updated.id.isEmpty()) {
        updated.id = QUuid::createUuid().toString(QUuid::Id128);
    }

    bool replaced = false;
    for (int i = 0; i < m_zones.size(); ++i) {
        if (m_zones[i].id == updated.id) {
            m_zones[i] = updated;
            replaced = true;
            break;
        }
    }
    if (!replaced) {
        m_zones.append(updated);
    }

    saveConfig();
    registerHotkeys();
    emit zonesChanged();
}

void WindowManager::removeZone(const QString &zoneId)
{
    for (int i = 0; i < m_zones.size(); ++i) {
        if (m_zones[i].id == zoneId) {
            m_zones.removeAt(i);
            saveConfig();
            registerHotkeys();
            emit zonesChanged();
            return;
        }
    }
}

void WindowManager::setAlwaysOnTopShortcut(const QString &shortcut)
{
    m_pinShortcut = shortcut.trimmed();
    saveConfig();
    registerHotkeys();
}

void WindowManager::setOpacityDownShortcut(const QString &shortcut)
{
    m_opacityDownShortcut = shortcut.trimmed();
    saveConfig();
    registerHotkeys();
}

void WindowManager::setOpacityUpShortcut(const QString &shortcut)
{
    m_opacityUpShortcut = shortcut.trimmed();
    saveConfig();
    registerHotkeys();
}

bool WindowManager::snapForegroundWindow(const QString &zoneId)
{
#ifdef Q_OS_WIN
    HWND hwnd = GetForegroundWindow();
    if (!hwnd) return false;
    return snapWindow(reinterpret_cast<quintptr>(hwnd), zoneId);
#else
    Q_UNUSED(zoneId);
    return false;
#endif
}

bool WindowManager::snapWindow(quintptr hwndValue, const QString &zoneId)
{
#ifdef Q_OS_WIN
    HWND hwnd = reinterpret_cast<HWND>(hwndValue);
    if (!hwnd || !IsWindow(hwnd)) {
        return false;
    }

    SnapZone targetZone;
    bool found = false;
    for (const SnapZone &z : m_zones) {
        if (z.id == zoneId) {
            targetZone = z;
            found = true;
            break;
        }
    }
    if (!found) {
        return false;
    }

    HMONITOR monitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = {};
    mi.cbSize = sizeof(MONITORINFO);
    if (!GetMonitorInfoW(monitor, &mi)) {
        return false;
    }

    if (IsZoomed(hwnd) || IsIconic(hwnd)) {
        ShowWindow(hwnd, SW_RESTORE);
    }

    const int workW = mi.rcWork.right - mi.rcWork.left;
    const int workH = mi.rcWork.bottom - mi.rcWork.top;

    const int x = mi.rcWork.left + static_cast<int>(targetZone.xPct * workW);
    const int y = mi.rcWork.top + static_cast<int>(targetZone.yPct * workH);
    const int w = static_cast<int>(targetZone.wPct * workW);
    const int h = static_cast<int>(targetZone.hPct * workH);

    return SetWindowPos(hwnd, nullptr, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE) != FALSE;
#else
    Q_UNUSED(hwndValue);
    Q_UNUSED(zoneId);
    return false;
#endif
}

bool WindowManager::toggleAlwaysOnTopForeground()
{
#ifdef Q_OS_WIN
    HWND hwnd = GetForegroundWindow();
    if (!hwnd) return false;
    return toggleAlwaysOnTop(reinterpret_cast<quintptr>(hwnd));
#else
    return false;
#endif
}

bool WindowManager::toggleAlwaysOnTop(quintptr hwndValue)
{
#ifdef Q_OS_WIN
    HWND hwnd = reinterpret_cast<HWND>(hwndValue);
    if (!hwnd || !IsWindow(hwnd)) {
        return false;
    }

    const LONG_PTR exStyle = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    const bool isTopMost = (exStyle & WS_EX_TOPMOST) != 0;
    const HWND insertAfter = isTopMost ? HWND_NOTOPMOST : HWND_TOPMOST;
    const bool ok = SetWindowPos(hwnd, insertAfter, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE) != FALSE;

    if (ok) {
        wchar_t titleBuf[256] = {};
        GetWindowTextW(hwnd, titleBuf, 255);
        const QString title = QString::fromWCharArray(titleBuf);
        emit statusMessage(
            QStringLiteral("Always on Top"),
            QStringLiteral("%1: %2").arg(isTopMost ? QStringLiteral("Unpinned") : QStringLiteral("Pinned"),
                                         title.isEmpty() ? QStringLiteral("Window") : title));
    }
    return ok;
#else
    Q_UNUSED(hwndValue);
    return false;
#endif
}

bool WindowManager::setWindowOpacity(quintptr hwndValue, int opacityPercent)
{
#ifdef Q_OS_WIN
    HWND hwnd = reinterpret_cast<HWND>(hwndValue);
    if (!hwnd || !IsWindow(hwnd)) {
        return false;
    }

    const int clamped = qBound(20, opacityPercent, 100);
    LONG_PTR exStyle = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);

    if (clamped >= 100) {
        SetLayeredWindowAttributes(hwnd, 0, 255, LWA_ALPHA);
        SetWindowLongPtrW(hwnd, GWL_EXSTYLE, exStyle & ~WS_EX_LAYERED);
        return true;
    }

    if ((exStyle & WS_EX_LAYERED) == 0) {
        SetWindowLongPtrW(hwnd, GWL_EXSTYLE, exStyle | WS_EX_LAYERED);
    }
    const BYTE alpha = static_cast<BYTE>((clamped * 255) / 100);
    return SetLayeredWindowAttributes(hwnd, 0, alpha, LWA_ALPHA) != FALSE;
#else
    Q_UNUSED(hwndValue);
    Q_UNUSED(opacityPercent);
    return false;
#endif
}

bool WindowManager::adjustForegroundOpacity(int deltaPercent)
{
#ifdef Q_OS_WIN
    HWND hwnd = GetForegroundWindow();
    if (!hwnd || !IsWindow(hwnd)) {
        return false;
    }

    int currentPct = 100;
    const LONG_PTR exStyle = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if (exStyle & WS_EX_LAYERED) {
        BYTE alpha = 255;
        DWORD flags = 0;
        if (GetLayeredWindowAttributes(hwnd, nullptr, &alpha, &flags) && (flags & LWA_ALPHA)) {
            currentPct = qRound((alpha * 100.0) / 255.0);
        }
    }

    const int nextPct = qBound(20, currentPct + deltaPercent, 100);
    const bool ok = setWindowOpacity(reinterpret_cast<quintptr>(hwnd), nextPct);
    if (ok) {
        emit statusMessage(QStringLiteral("Window Opacity"), QStringLiteral("Opacity set to %1%").arg(nextPct));
    }
    return ok;
#else
    Q_UNUSED(deltaPercent);
    return false;
#endif
}

QList<OpenWindowInfo> WindowManager::listOpenWindows() const
{
    QList<OpenWindowInfo> result;
#ifdef Q_OS_WIN
    struct EnumCtx {
        QList<OpenWindowInfo> *list;
        DWORD selfPid;
    } ctx{&result, GetCurrentProcessId()};

    EnumWindows([](HWND hwnd, LPARAM lParam) -> BOOL {
        auto *c = reinterpret_cast<EnumCtx *>(lParam);
        if (!IsWindowVisible(hwnd) || IsIconic(hwnd)) {
            return TRUE;
        }
        const int len = GetWindowTextLengthW(hwnd);
        if (len <= 0) {
            return TRUE;
        }

        DWORD pid = 0;
        GetWindowThreadProcessId(hwnd, &pid);
        if (pid == c->selfPid) {
            return TRUE;
        }

        wchar_t titleBuf[256] = {};
        GetWindowTextW(hwnd, titleBuf, 255);
        const QString title = QString::fromWCharArray(titleBuf).trimmed();
        if (title.isEmpty()) {
            return TRUE;
        }

        QString procName;
        HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        if (proc) {
            wchar_t pathBuf[MAX_PATH] = {};
            DWORD pathLen = MAX_PATH;
            if (QueryFullProcessImageNameW(proc, 0, pathBuf, &pathLen)) {
                const QString fullPath = QString::fromWCharArray(pathBuf, static_cast<int>(pathLen));
                const int slash = qMax(fullPath.lastIndexOf(QLatin1Char('\\')), fullPath.lastIndexOf(QLatin1Char('/')));
                procName = slash >= 0 ? fullPath.mid(slash + 1) : fullPath;
            }
            CloseHandle(proc);
        }

        const LONG_PTR exStyle = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
        int opacityPct = 100;
        if (exStyle & WS_EX_LAYERED) {
            BYTE alpha = 255;
            DWORD flags = 0;
            if (GetLayeredWindowAttributes(hwnd, nullptr, &alpha, &flags) && (flags & LWA_ALPHA)) {
                opacityPct = qRound((alpha * 100.0) / 255.0);
            }
        }

        OpenWindowInfo info;
        info.hwnd = reinterpret_cast<quintptr>(hwnd);
        info.title = title;
        info.processName = procName;
        info.alwaysOnTop = (exStyle & WS_EX_TOPMOST) != 0;
        info.opacityPercent = opacityPct;
        c->list->append(info);
        return TRUE;
    }, reinterpret_cast<LPARAM>(&ctx));
#endif
    return result;
}
