#ifndef MACROMANAGERWIDGET_H
#define MACROMANAGERWIDGET_H

#include <QWidget>
#include "macromanager.h"
#include "../moduleinfo.h"
#include <QListWidgetItem>
#include "macro.h"

namespace Ui {
class MacroManagerWidget;
}

class MacroManagerWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MacroManagerWidget(MacroManager* manager, const ModuleInfo& info, QWidget *parent = nullptr);
    ~MacroManagerWidget();

private:
    Ui::MacroManagerWidget *ui;
    MacroManager* manager;
    QSharedPointer<Macro> currentMacro;

    void updateDetailPane();
    void updateActionList();

    bool eventFilter(QObject *watched, QEvent *event) override;

    void populateMacroList();

private slots:
    void onSequenceRecorded(const QString &sequence);
    void onMacroAdded(QSharedPointer<Macro> macro);
    void onMacroRemoved(QSharedPointer<Macro> macro);

    void on_addMacroButton_clicked();
    void on_macroListWidget_currentItemChanged(QListWidgetItem *current, QListWidgetItem *previous);
    void on_macroNameEdit_textChanged(const QString &text);
    void on_macroHotkeyEdit_keySequenceChanged(const QKeySequence &keySequence);
    void on_addActionButton_clicked();
    void on_executeMacroButton_clicked();
    void on_removeMacroButton_clicked();
    void on_removeActionButton_clicked();
    void on_actionListWidget_itemDoubleClicked(QListWidgetItem *item);

    void onHotkeyStatus(QString macroName, bool success, QString message);

    void on_generateAiMacroButton_clicked();
    void onAiMacroGenerated(QSharedPointer<Macro> macro);
    void onAiGenerationFailed(const QString &errorMsg);
    void on_recordMacroButton_clicked();

private:
    class AIManager *aiManager;
    class MacroRecorder *macroRecorder;
};

#endif // MACROMANAGERWIDGET_H
