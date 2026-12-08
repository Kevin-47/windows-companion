#ifndef APPCONTROLLER_H
#define APPCONTROLLER_H

#include <QObject>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QMainWindow>
#include <qhotkey.h>
#include "MacroManager/macromanager.h"
#include <HotkeyManager/hotkeymanager.h>
#include <LocalShareServer/localshareserver.h>
#include <FileShare/filesharemanager.h>
#include <ClipboardSync/clipboardsyncmanager.h>
#include <WindowTools/windowmanager.h>
#include <TextExpander/textexpandermanager.h>
#include <ScreenTools/screentoolmanager.h>

class QuickLauncher;

class AppController : public QObject
{
    Q_OBJECT
public:
    explicit AppController(QMainWindow * window, QObject *parent = nullptr);
    ~AppController() override;
    void start();
    MacroManager* getMacroManager() const { return macroManager; }
    LocalShareServer* getShareServer() const { return shareServer; }
    FileShareManager* getFileShareManager() const { return fileShareManager; }
    ClipboardSyncManager* getClipboardSyncManager() const { return clipboardSyncManager; }
    WindowManager* getWindowManager() const { return windowManager; }
    TextExpanderManager* getTextExpanderManager() const { return textExpanderManager; }
    ScreenToolManager* getScreenToolManager() const { return screenToolManager; }
    QuickLauncher* getQuickLauncher() const { return quickLauncher; }
    bool isClipboardSyncEnabled() const;

public slots:
    void setClipboardSyncEnabled(bool enabled);
    void setQuickLauncherShortcut(const QString &shortcut);

private:
    QSystemTrayIcon *trayIcon;
    QMenu *trayMenu;
    QMainWindow *mainWindow;
    HotkeyManager* hotkeyManager;
    MacroManager* macroManager;
    LocalShareServer* shareServer;
    FileShareManager* fileShareManager;
    ClipboardSyncManager* clipboardSyncManager;
    WindowManager* windowManager = nullptr;
    TextExpanderManager* textExpanderManager = nullptr;
    ScreenToolManager* screenToolManager = nullptr;
    QuickLauncher* quickLauncher = nullptr;
    QHotkey* quickLauncherHotkey = nullptr;
    bool clipboardSyncEnabled = true;

    void setupTray();
    void setupBackgroundTasks();

private slots:
    void onSystemClipboardChanged();
    void onMobileNotificationReceived(const QString &title, const QString &body, const QString &appName);
    void onMediaControlRequested(const QString &action);

signals:
};

#endif // APPCONTROLLER_H
