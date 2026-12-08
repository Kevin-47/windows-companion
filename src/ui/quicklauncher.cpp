#include "quicklauncher.h"
#include "MacroManager/macromanager.h"
#include "ClipboardSync/clipboardhistorystore.h"
#include "WindowTools/windowmanager.h"
#include "ScreenTools/screentoolmanager.h"
#include "Utils/appdiscoverymanager.h"
#include "Actions/openappaction.h"
#include "AI/aimanager.h"
#include <QTimer>

#include <QApplication>
#include <QClipboard>
#include <QEvent>
#include <QFileIconProvider>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScreen>
#include <QVBoxLayout>

namespace {
constexpr int RoleKind = Qt::UserRole;
constexpr int RolePayload = Qt::UserRole + 1;
constexpr int RoleMacro = Qt::UserRole + 2;
}

QuickLauncher::QuickLauncher(MacroManager *macroManager,
                             ClipboardHistoryStore *clipboardStore,
                             QWidget *parent)
    : QWidget(parent)
    , m_macroManager(macroManager)
    , m_clipboardStore(clipboardStore)
{
    m_aiManager = new AIManager(this);
    connect(m_aiManager, &AIManager::promptAnswered, this, &QuickLauncher::onPromptAnswered);
    connect(m_aiManager, &AIManager::promptFailed, this, &QuickLauncher::onPromptFailed);

    setupUi();
}

void QuickLauncher::setUtilities(WindowManager *windowManager, ScreenToolManager *screenToolManager)
{
    m_windowManager = windowManager;
    m_screenToolManager = screenToolManager;
}

void QuickLauncher::setupUi()
{
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    setAttribute(Qt::WA_TranslucentBackground);
    setFixedWidth(640);

    QVBoxLayout *outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(10, 10, 10, 10);

    m_container = new QWidget(this);
    m_container->setObjectName(QStringLiteral("quickLauncherContainer"));
    m_container->setStyleSheet(QStringLiteral(
        "QWidget#quickLauncherContainer {"
        "  background-color: #1e1e1e;"
        "  border: 1px solid #3c3c3c;"
        "  border-radius: 12px;"
        "}"
        "QLineEdit {"
        "  background-color: #282828;"
        "  border: 1px solid #3a3a3a;"
        "  border-bottom: 2px solid #60cdff;"
        "  border-radius: 8px;"
        "  padding: 10px 14px;"
        "  font-size: 15px;"
        "  color: #ffffff;"
        "}"
        "QListWidget {"
        "  background-color: transparent;"
        "  border: none;"
        "  outline: none;"
        "}"
        "QListWidget::item {"
        "  padding: 8px 12px;"
        "  border-radius: 6px;"
        "  color: #f0f0f0;"
        "}"
        "QListWidget::item:selected {"
        "  background-color: rgba(96, 205, 255, 45);"
        "  border-left: 3px solid #60cdff;"
        "}"
        "QPlainTextEdit {"
        "  background-color: #252525;"
        "  border: 1px solid #3a3a3a;"
        "  border-radius: 8px;"
        "  padding: 8px;"
        "  color: #f0f0f0;"
        "}"
    ));

    QVBoxLayout *innerLayout = new QVBoxLayout(m_container);
    innerLayout->setContentsMargins(14, 14, 14, 14);
    innerLayout->setSpacing(10);

    m_searchEdit = new QLineEdit(m_container);
    m_searchEdit->setPlaceholderText(QStringLiteral("Run macro, launch app, search clipboard, or type 'ai: <prompt>'..."));
    m_searchEdit->installEventFilter(this);
    innerLayout->addWidget(m_searchEdit);

    m_resultsList = new QListWidget(m_container);
    m_resultsList->setMaximumHeight(340);
    m_resultsList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    innerLayout->addWidget(m_resultsList);

    // Inline AI response panel (hidden by default)
    m_aiPanel = new QWidget(m_container);
    QVBoxLayout *aiLayout = new QVBoxLayout(m_aiPanel);
    aiLayout->setContentsMargins(0, 0, 0, 0);
    aiLayout->setSpacing(8);

    m_aiStatusLabel = new QLabel(m_aiPanel);
    m_aiStatusLabel->setStyleSheet(QStringLiteral("color: #60cdff; font-weight: bold;"));
    aiLayout->addWidget(m_aiStatusLabel);

    m_aiResponseEdit = new QPlainTextEdit(m_aiPanel);
    m_aiResponseEdit->setReadOnly(true);
    m_aiResponseEdit->setMinimumHeight(180);
    m_aiResponseEdit->setMaximumHeight(260);
    aiLayout->addWidget(m_aiResponseEdit);

    QHBoxLayout *aiBtnLayout = new QHBoxLayout();
    m_backAiBtn = new QPushButton(QStringLiteral("Back to Search"), m_aiPanel);
    m_copyAiBtn = new QPushButton(QStringLiteral("Copy Answer"), m_aiPanel);
    aiBtnLayout->addStretch();
    aiBtnLayout->addWidget(m_backAiBtn);
    aiBtnLayout->addWidget(m_copyAiBtn);
    aiLayout->addLayout(aiBtnLayout);

    m_aiPanel->hide();
    innerLayout->addWidget(m_aiPanel);

    outerLayout->addWidget(m_container);

    connect(m_searchEdit, &QLineEdit::textChanged, this, &QuickLauncher::onQueryChanged);
    connect(m_resultsList, &QListWidget::itemActivated, this, &QuickLauncher::onItemActivated);
    connect(m_resultsList, &QListWidget::itemDoubleClicked, this, &QuickLauncher::onItemActivated);
    connect(m_backAiBtn, &QPushButton::clicked, this, &QuickLauncher::hideAiResponsePanel);
    connect(m_copyAiBtn, &QPushButton::clicked, this, &QuickLauncher::onCopyAiResponse);
}

void QuickLauncher::togglePalette()
{
    if (isVisible()) {
        hide();
    } else {
        openPalette();
    }
}

void QuickLauncher::openPalette()
{
    if (!m_appsScanned) {
        AppDiscoveryManager::instance()->scanInstalledApps();
        m_appsScanned = true;
    }

    hideAiResponsePanel();
    m_searchEdit->clear();
    populateResults(QString());

    QScreen *screen = QGuiApplication::screenAt(QCursor::pos());
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }
    if (screen) {
        const QRect geo = screen->availableGeometry();
        adjustSize();
        const int x = geo.x() + (geo.width() - width()) / 2;
        const int y = geo.y() + geo.height() / 5;
        move(x, y);
    }

    show();
    raise();
    activateWindow();
    m_searchEdit->setFocus(Qt::ShortcutFocusReason);
}

bool QuickLauncher::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_searchEdit && event->type() == QEvent::KeyPress) {
        QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);
        const int key = keyEvent->key();

        if (key == Qt::Key_Escape) {
            if (m_aiPanel->isVisible()) {
                hideAiResponsePanel();
            } else {
                hide();
            }
            return true;
        }
        if (key == Qt::Key_Down) {
            if (m_resultsList->count() > 0) {
                int next = qMin(m_resultsList->currentRow() + 1, m_resultsList->count() - 1);
                m_resultsList->setCurrentRow(next);
            }
            return true;
        }
        if (key == Qt::Key_Up) {
            if (m_resultsList->count() > 0) {
                int prev = qMax(m_resultsList->currentRow() - 1, 0);
                m_resultsList->setCurrentRow(prev);
            }
            return true;
        }
        if (key == Qt::Key_Return || key == Qt::Key_Enter) {
            if (QListWidgetItem *item = m_resultsList->currentItem()) {
                executeItem(item);
            }
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void QuickLauncher::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::ActivationChange && !isActiveWindow()) {
        hide();
    }
    QWidget::changeEvent(event);
}

void QuickLauncher::onQueryChanged(const QString &query)
{
    if (m_aiPanel->isVisible()) {
        hideAiResponsePanel();
    }
    populateResults(query);
}

void QuickLauncher::populateResults(const QString &query)
{
    m_resultsList->clear();
    const QString trimmed = query.trimmed();

    // Direct AI prefix: "ai: <prompt>" or "ask: <prompt>"
    QString aiQuery;
    if (trimmed.startsWith(QStringLiteral("ai:"), Qt::CaseInsensitive)) {
        aiQuery = trimmed.mid(3).trimmed();
    } else if (trimmed.startsWith(QStringLiteral("ask:"), Qt::CaseInsensitive)) {
        aiQuery = trimmed.mid(4).trimmed();
    }

    if (!aiQuery.isEmpty()) {
        QListWidgetItem *aiItem = new QListWidgetItem(
            QStringLiteral("✨ Ask Gemini AI: \"%1\"").arg(aiQuery), m_resultsList);
        aiItem->setData(RoleKind, KindAiPrompt);
        aiItem->setData(RolePayload, aiQuery);
        m_resultsList->setCurrentRow(0);
        return;
    }

    // 1. Macros
    if (m_macroManager) {
        const auto macros = m_macroManager->getMacros();
        for (const auto &macro : macros) {
            if (!macro) continue;
            if (trimmed.isEmpty() || macro->name.contains(trimmed, Qt::CaseInsensitive)) {
                const QString shortcutInfo = macro->shortcut.isEmpty()
                                                 ? QStringLiteral("%1 action(s)").arg(macro->actions.size())
                                                 : macro->shortcut;
                QListWidgetItem *item = new QListWidgetItem(
                    QStringLiteral("⚡ [Macro] %1  —  %2").arg(macro->name, shortcutInfo), m_resultsList);
                item->setData(RoleKind, KindMacro);
                item->setData(RoleMacro, QVariant::fromValue(macro));
            }
        }
    }

    // 1.5 Built-in Utility Commands (Color Picker, Quick OCR, Always-on-Top, Snap Zones)
    auto addUtility = [this, &trimmed](const QString &label, const QString &actionId) {
        if (trimmed.isEmpty() || label.contains(trimmed, Qt::CaseInsensitive)) {
            QListWidgetItem *item = new QListWidgetItem(label, m_resultsList);
            item->setData(RoleKind, KindUtility);
            item->setData(RolePayload, actionId);
        }
    };
    if (m_screenToolManager) {
        addUtility(QStringLiteral("🎨 [Tool] Pick Screen Color (Eyedropper)"), QStringLiteral("tool:color"));
        addUtility(QStringLiteral("🔍 [Tool] Quick OCR Screen Region"), QStringLiteral("tool:ocr"));
    }
    if (m_windowManager) {
        addUtility(QStringLiteral("📌 [Window] Toggle Always-on-Top"), QStringLiteral("win:pin"));
        if (!trimmed.isEmpty()) {
            for (const SnapZone &z : m_windowManager->getSnapZones()) {
                const QString label = QStringLiteral("🪟 [Snap] %1").arg(z.name);
                if (label.contains(trimmed, Qt::CaseInsensitive)) {
                    addUtility(label, QStringLiteral("snap:") + z.id);
                }
            }
        }
    }

    // 2. Installed Apps
    const QMap<QString, QString> apps = AppDiscoveryManager::instance()->getInstalledApps();
    QFileIconProvider iconProvider;
    int appCount = 0;
    const int maxApps = trimmed.isEmpty() ? 5 : 15;
    for (auto it = apps.constBegin(); it != apps.constEnd(); ++it) {
        if (appCount >= maxApps) break;
        const QString &appName = it.key();
        const QString &appPath = it.value();
        if (trimmed.isEmpty() || appName.contains(trimmed, Qt::CaseInsensitive)) {
            QListWidgetItem *item = new QListWidgetItem(
                iconProvider.icon(QFileInfo(appPath)),
                QStringLiteral("🚀 [App] %1").arg(appName),
                m_resultsList);
            item->setData(RoleKind, KindApp);
            item->setData(RolePayload, appPath);
            ++appCount;
        }
    }

    // 3. Clipboard History
    if (m_clipboardStore) {
        const auto clips = m_clipboardStore->getItems(trimmed, trimmed.isEmpty() ? 5 : 12);
        for (const auto &clip : clips) {
            if (clip.contentType != QLatin1String("text") || clip.content.isEmpty()) {
                continue;
            }
            QString preview = clip.content.simplified();
            if (preview.length() > 75) {
                preview = preview.left(75) + QStringLiteral("...");
            }
            const QString badge = clip.pinned ? QStringLiteral("📌 [Clip]") : QStringLiteral("📋 [Clip]");
            QListWidgetItem *item = new QListWidgetItem(
                QStringLiteral("%1 %2").arg(badge, preview), m_resultsList);
            item->setData(RoleKind, KindClipboard);
            item->setData(RolePayload, clip.content);
        }
    }

    // 4. One-off AI prompt fallback for any non-empty query
    if (!trimmed.isEmpty()) {
        QListWidgetItem *aiItem = new QListWidgetItem(
            QStringLiteral("✨ Ask Gemini AI: \"%1\"").arg(trimmed), m_resultsList);
        aiItem->setData(RoleKind, KindAiPrompt);
        aiItem->setData(RolePayload, trimmed);
    }

    if (m_resultsList->count() > 0) {
        m_resultsList->setCurrentRow(0);
    }
    adjustSize();
}

void QuickLauncher::onItemActivated(QListWidgetItem *item)
{
    executeItem(item);
}

void QuickLauncher::executeItem(QListWidgetItem *item)
{
    if (!item) return;

    const int kind = item->data(RoleKind).toInt();
    if (kind == KindMacro) {
        auto macro = item->data(RoleMacro).value<QSharedPointer<Macro>>();
        hide();
        if (macro) {
            macro->execute();
        }
    } else if (kind == KindApp) {
        const QString path = item->data(RolePayload).toString();
        hide();
        if (!path.isEmpty()) {
            OpenAppAction action(path);
            action.execute();
        }
    } else if (kind == KindClipboard) {
        const QString text = item->data(RolePayload).toString();
        hide();
        if (QClipboard *cb = QGuiApplication::clipboard()) {
            cb->setText(text);
        }
    } else if (kind == KindUtility) {
        const QString cmd = item->data(RolePayload).toString();
        hide();
        QTimer::singleShot(140, this, [this, cmd]() {
            if (cmd == QLatin1String("tool:color") && m_screenToolManager) {
                m_screenToolManager->startColorPicker();
            } else if (cmd == QLatin1String("tool:ocr") && m_screenToolManager) {
                m_screenToolManager->startQuickOcr();
            } else if (cmd == QLatin1String("win:pin") && m_windowManager) {
                m_windowManager->toggleAlwaysOnTopForeground();
            } else if (cmd.startsWith(QLatin1String("snap:")) && m_windowManager) {
                m_windowManager->snapForegroundWindow(cmd.mid(5));
            }
        });
    } else if (kind == KindAiPrompt) {
        const QString prompt = item->data(RolePayload).toString();
        if (!m_aiManager->askPrompt(prompt)) {
            showAiResponsePanel(
                QStringLiteral("Gemini API Key Missing"),
                QStringLiteral("Please add your Gemini API Key in Settings to use Quick Launcher AI prompts."),
                false);
        } else {
            showAiResponsePanel(QStringLiteral("Asking Gemini AI..."), QStringLiteral("Thinking..."), true);
        }
    }
}

void QuickLauncher::showAiResponsePanel(const QString &title, const QString &text, bool isLoading)
{
    m_resultsList->hide();
    m_aiStatusLabel->setText(title);
    m_aiResponseEdit->setPlainText(text);
    m_copyAiBtn->setEnabled(!isLoading);
    m_aiPanel->show();
    adjustSize();
}

void QuickLauncher::hideAiResponsePanel()
{
    m_aiPanel->hide();
    m_resultsList->show();
    adjustSize();
    m_searchEdit->setFocus();
}

void QuickLauncher::onPromptAnswered(const QString &answer)
{
    showAiResponsePanel(QStringLiteral("✨ Gemini AI Answer"), answer, false);
}

void QuickLauncher::onPromptFailed(const QString &errorMsg)
{
    showAiResponsePanel(QStringLiteral("AI Request Failed"), errorMsg, false);
}

void QuickLauncher::onCopyAiResponse()
{
    if (QClipboard *cb = QGuiApplication::clipboard()) {
        cb->setText(m_aiResponseEdit->toPlainText());
    }
    hide();
}
