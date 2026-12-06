// Author: kevingeorge
#ifndef CLIPBOARDSYNCWIDGET_H
#define CLIPBOARDSYNCWIDGET_H

#include <QWidget>
#include <QList>
#include "moduleinfo.h"
#include "clipboardhistorystore.h"

class ClipboardSyncManager;
class AppController;
class AIManager;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPushButton;
class QComboBox;
class QLabel;

namespace Ui {
class ClipboardSyncWidget;
}

class ClipboardSyncWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ClipboardSyncWidget(AppController* controller, // <-- ADD controller
                                 ClipboardSyncManager* manager,
                                 const ModuleInfo& info,
                                 QWidget *parent = nullptr);
    ~ClipboardSyncWidget();

private:
    void setupHistoryUi();
    void refreshHistoryList();
    int selectedItemIndex() const;

    Ui::ClipboardSyncWidget *ui;
    ClipboardSyncManager* manager;
    AppController* controller;
    AIManager* aiManager = nullptr;

    QLineEdit *searchEdit = nullptr;
    QListWidget *historyList = nullptr;
    QPushButton *copyButton = nullptr;
    QPushButton *pinButton = nullptr;
    QPushButton *deleteButton = nullptr;
    QPushButton *clearButton = nullptr;
    QComboBox *aiActionCombo = nullptr;
    QPushButton *runAiButton = nullptr;
    QLabel *statusLabel = nullptr;
    QList<ClipboardHistoryItem> currentItems;

private slots:
    void on_enableClipboardSyncCheckbox_toggled(bool checked);
    void onSearchTextChanged(const QString &text);
    void onHistoryChanged();
    void onCopyClicked();
    void onPinClicked();
    void onDeleteClicked();
    void onClearUnpinnedClicked();
    void onRunAiClicked();
    void onAiTextTransformed(const QString &result);
    void onAiTextTransformFailed(const QString &error);
};

#endif // CLIPBOARDSYNCWIDGET_H
