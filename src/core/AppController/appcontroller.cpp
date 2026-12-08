// Author: kevingeorge
#include "appcontroller.h"
#include "quicklauncher.h"
#include <QIcon>
#include <QMenu>
#include <QDebug>
#include <QApplication>
#include <QGuiApplication> // ADD FOR CLIPBOARD
#include <QClipboard>
#include <QMimeData>
#include <QSettings>
#include <QImage>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

AppController::AppController(QMainWindow *window, QObject *parent)
    : QObject(parent), mainWindow(window)
{
    macroManager = new MacroManager(this);
    hotkeyManager = new HotkeyManager(this);
    shareServer = new LocalShareServer(this);
    fileShareManager = new FileShareManager(this);
    clipboardSyncManager = new ClipboardSyncManager(this);
    windowManager = new WindowManager(this);
    textExpanderManager = new TextExpanderManager(this);
    screenToolManager = new ScreenToolManager(this);

    auto showToast = [this](const QString &title, const QString &message) {
        if (trayIcon) {
            trayIcon->showMessage(title, message, QSystemTrayIcon::Information, 3500);
        }
    };
    connect(windowManager, &WindowManager::statusMessage, this, showToast);
    connect(screenToolManager, &ScreenToolManager::statusMessage, this, showToast);

    shareServer->setFileShareManager(fileShareManager);
    shareServer->setClipboardSyncManager(clipboardSyncManager);

    QSettings settings;
    clipboardSyncEnabled = settings.value("clipboardSyncEnabled", true).toBool();

    connect(macroManager, &MacroManager::macroAdded, hotkeyManager, &HotkeyManager::registerMacro);
    connect(macroManager, &MacroManager::macroRemoved, hotkeyManager, &HotkeyManager::unregisterMacro);
    connect(macroManager, &MacroManager::macroEdited, hotkeyManager, &HotkeyManager::reregisterMacro);
    connect(hotkeyManager, &HotkeyManager::hotkeyStatusChanged, macroManager, [this](QSharedPointer<Macro> macro, bool success, QString message) {
        emit macroManager->hotkeyStatus(macro->name, success, message);
    });

    // Load macros after the connections are made
    macroManager->loadMacros();

    // Initialize Quick Launcher command palette & global hotkey
    quickLauncher = new QuickLauncher(macroManager, clipboardSyncManager->getHistoryStore());
    quickLauncher->setUtilities(windowManager, screenToolManager);
    quickLauncherHotkey = new QHotkey(this);
    connect(quickLauncherHotkey, &QHotkey::activated, quickLauncher, &QuickLauncher::togglePalette);
    const QString launcherShortcut = settings.value("quickLauncherShortcut", QStringLiteral("Ctrl+Space")).toString();
    setQuickLauncherShortcut(launcherShortcut);

    connect(QGuiApplication::clipboard(), &QClipboard::dataChanged, this, &AppController::onSystemClipboardChanged);
    connect(shareServer, &LocalShareServer::mobileNotificationReceived, this, &AppController::onMobileNotificationReceived);
    connect(shareServer, &LocalShareServer::mediaControlRequested, this, &AppController::onMediaControlRequested);
    
    // Listen for clipboard updates from the phone
    connect(clipboardSyncManager, &ClipboardSyncManager::pcClipboardUpdateRequested, this, [this](const QString &text){
        if (clipboardSyncEnabled) {
            // Block our own signals temporarily to avoid a ping-pong loop
            QClipboard* clipboard = QGuiApplication::clipboard();
            clipboard->blockSignals(true);
            clipboard->setText(text);
            clipboard->blockSignals(false);
            
            // Also notify UI or other components if needed
            qDebug() << "AppController: PC Clipboard updated from mobile.";
        }
    });
}

AppController::~AppController()
{
    delete quickLauncher;
    quickLauncher = nullptr;
}

void AppController::start()
{
    setupTray();
}

bool AppController::isClipboardSyncEnabled() const
{
    return clipboardSyncEnabled;
}

void AppController::setClipboardSyncEnabled(bool enabled)
{
    if (clipboardSyncEnabled != enabled) {
        clipboardSyncEnabled = enabled;
        qDebug() << "AppController: Clipboard Sync set to" << enabled;

        // --- SAVE SETTING ---
        QSettings settings;
        settings.setValue("clipboardSyncEnabled", clipboardSyncEnabled); // <-- SAVE VALUE

        // Optional: If disabling, maybe clear the last pushed text?
        // if (!enabled) {
        //    m_clipboardSyncManager->updateClipboardText("");
        //    m_shareServer->pushTextToClients("");
        // }
    }
}

void AppController::onSystemClipboardChanged()
{
    // --- ADD CHECK ---
    if (!clipboardSyncEnabled) { // <-- CHECK IF ENABLED
        return; // Do nothing if sync is disabled
    }

    QClipboard *clipboard = QGuiApplication::clipboard();
    const QMimeData *mimeData = clipboard->mimeData();

    if (mimeData->hasText()) {
        QString text = clipboard->text();
        qDebug() << "AppController: Clipboard changed (text, SYNCING):" << text.left(50) << "...";
        clipboardSyncManager->updateClipboardText(text);
        shareServer->pushTextToClients(text);
    } else if (mimeData->hasImage()) {
        QImage img = clipboard->image();
        if (!img.isNull()) {
            qDebug() << "AppController: Clipboard changed (image):" << img.size();
            clipboardSyncManager->updateClipboardImage(img);
        }
    }
}

void AppController::onMobileNotificationReceived(const QString &title, const QString &body, const QString &appName)
{
    if (!trayIcon) {
        return;
    }
    const QString displayTitle = appName.isEmpty() ? title : QStringLiteral("[%1] %2").arg(appName, title);
    trayIcon->showMessage(displayTitle, body, QSystemTrayIcon::Information, 5000);
}

void AppController::onMediaControlRequested(const QString &action)
{
#ifdef Q_OS_WIN
    WORD vk = 0;
    if (action == QLatin1String("play_pause")) {
        vk = VK_MEDIA_PLAY_PAUSE;
    } else if (action == QLatin1String("next")) {
        vk = VK_MEDIA_NEXT_TRACK;
    } else if (action == QLatin1String("prev")) {
        vk = VK_MEDIA_PREV_TRACK;
    } else if (action == QLatin1String("vol_up")) {
        vk = VK_VOLUME_UP;
    } else if (action == QLatin1String("vol_down")) {
        vk = VK_VOLUME_DOWN;
    } else if (action == QLatin1String("mute")) {
        vk = VK_VOLUME_MUTE;
    }

    if (vk != 0) {
        INPUT inputs[2] = {};
        inputs[0].type = INPUT_KEYBOARD;
        inputs[0].ki.wVk = vk;
        inputs[1].type = INPUT_KEYBOARD;
        inputs[1].ki.wVk = vk;
        inputs[1].ki.dwFlags = KEYEVENTF_KEYUP;
        SendInput(2, inputs, sizeof(INPUT));
    }
#else
    Q_UNUSED(action);
#endif
}

void AppController::setQuickLauncherShortcut(const QString &shortcut)
{
    if (!quickLauncherHotkey) {
        return;
    }

    quickLauncherHotkey->setRegistered(false);
    if (shortcut.isEmpty() || shortcut.compare(QLatin1String("Disabled"), Qt::CaseInsensitive) == 0) {
        return;
    }

    const QKeySequence seq(shortcut);
    if (!seq.isEmpty()) {
        quickLauncherHotkey->setShortcut(seq, true);
        if (!quickLauncherHotkey->isRegistered()) {
            qWarning() << "AppController: Failed to register Quick Launcher hotkey:" << shortcut;
        } else {
            qDebug() << "AppController: Quick Launcher hotkey registered:" << shortcut;
        }
    }
}

void AppController::setupTray(){
    trayIcon = new QSystemTrayIcon(this);
    trayIcon->setIcon(QIcon(":/resources/icons/app_icon.png"));
    trayIcon->setToolTip("windows-companion");

    trayMenu = new QMenu(nullptr);
    trayMenu->addAction("Quick Launcher", this, [this]() {
        if (quickLauncher) {
            quickLauncher->openPalette();
        }
    });
    trayMenu->addAction("Open", this, [=](){
        mainWindow->show();
    });
    trayMenu->addAction("Exit", qApp, &QApplication::quit);

    trayIcon->setContextMenu(trayMenu);
    trayIcon->show();
}


