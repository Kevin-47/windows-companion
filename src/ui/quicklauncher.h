#ifndef QUICKLAUNCHER_H
#define QUICKLAUNCHER_H

#include <QWidget>
#include <QSharedPointer>
#include "MacroManager/macro.h"

class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPlainTextEdit;
class QPushButton;
class QLabel;
class MacroManager;
class ClipboardHistoryStore;
class AIManager;
class WindowManager;
class ScreenToolManager;

class QuickLauncher : public QWidget
{
    Q_OBJECT
public:
    explicit QuickLauncher(MacroManager *macroManager,
                           ClipboardHistoryStore *clipboardStore,
                           QWidget *parent = nullptr);

    void setUtilities(WindowManager *windowManager, ScreenToolManager *screenToolManager);
    void togglePalette();
    void openPalette();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void changeEvent(QEvent *event) override;

private slots:
    void onQueryChanged(const QString &query);
    void onItemActivated(QListWidgetItem *item);
    void onPromptAnswered(const QString &answer);
    void onPromptFailed(const QString &errorMsg);
    void onCopyAiResponse();

private:
    enum EntryKind {
        KindMacro = 1,
        KindClipboard = 2,
        KindApp = 3,
        KindAiPrompt = 4,
        KindUtility = 5
    };

    void setupUi();
    void populateResults(const QString &query);
    void executeItem(QListWidgetItem *item);
    void showAiResponsePanel(const QString &title, const QString &text, bool isLoading = false);
    void hideAiResponsePanel();

    MacroManager *m_macroManager = nullptr;
    ClipboardHistoryStore *m_clipboardStore = nullptr;
    AIManager *m_aiManager = nullptr;
    WindowManager *m_windowManager = nullptr;
    ScreenToolManager *m_screenToolManager = nullptr;

    QWidget *m_container = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QListWidget *m_resultsList = nullptr;

    QWidget *m_aiPanel = nullptr;
    QLabel *m_aiStatusLabel = nullptr;
    QPlainTextEdit *m_aiResponseEdit = nullptr;
    QPushButton *m_copyAiBtn = nullptr;
    QPushButton *m_backAiBtn = nullptr;

    bool m_appsScanned = false;
};

#endif // QUICKLAUNCHER_H
