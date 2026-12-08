#include "macromanagerwidget.h"
#include "ui_macromanagerwidget.h"
#include "macromanager.h"
#include "macro.h"
#include "addactiondialog.h"
#include "addactiondialog.h"
#include <QListWidgetItem>
#include <QVariant>
#include <QMessageBox>
#include "HotkeyManager/hotkeyrecorder.h"
#include "aigeneratordialog.h"
#include "macrorecorder.h"
#include "../../core/AI/aimanager.h"

MacroManagerWidget::MacroManagerWidget(MacroManager* manager, const ModuleInfo& info, QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::MacroManagerWidget)
    , manager(manager)
{
    ui->setupUi(this);

    ui->titleLabel->setText(info.name);
    ui->descriptionLabel->setText(info.description);

    connect(manager, &MacroManager::macroAdded, this, &MacroManagerWidget::onMacroAdded);
    connect(manager, &MacroManager::macroRemoved, this, &MacroManagerWidget::onMacroRemoved);
    connect(manager, &MacroManager::hotkeyStatus, this, &MacroManagerWidget::onHotkeyStatus);
    // connect(ui->actionListWidget, &QListWidget::itemDoubleClicked, this, &MacroManagerWidget::on_actionListWidget_itemDoubleClicked);

    ui->rightPanel->setEnabled(false);

    ui->macroHotkeyEdit->installEventFilter(this);
    connect(HotkeyRecorder::instance(), &HotkeyRecorder::sequenceRecorded, this, &MacroManagerWidget::onSequenceRecorded);

    aiManager = new AIManager(this);
    connect(aiManager, &AIManager::macroGenerated, this, &MacroManagerWidget::onAiMacroGenerated);
    connect(aiManager, &AIManager::generationFailed, this, &MacroManagerWidget::onAiGenerationFailed);

    macroRecorder = new MacroRecorder(this);

    populateMacroList();
}

void MacroManagerWidget::populateMacroList()
{
    QList<QSharedPointer<Macro>> existingMacros = manager->getMacros();
    for (const QSharedPointer<Macro>& macro : existingMacros) {
        onMacroAdded(macro);
    }
}

void MacroManagerWidget::onHotkeyStatus(QString macroName, bool success, QString message)
{
    // Only show status for the macro we are currently editing
    if (currentMacro && currentMacro->name == macroName) {
        ui->hotkeyErrorLabel->setText(message);

        // Set the label color (red for error, green for success)
        if (success) {
            ui->hotkeyErrorLabel->setStyleSheet("color: green;");
        } else {
            ui->hotkeyErrorLabel->setStyleSheet("color: red;");
        }
    }
}

void MacroManagerWidget::onMacroAdded(QSharedPointer<Macro> macro)
{
    QListWidgetItem* item = new QListWidgetItem(macro->name, ui->macroListWidget);

    // This is the key: store the actual pointer inside the UI item
    // QVariant is like a box which can store anything. We want to store the shared pointer, but the function doesn't know that.
    // That's why it accepts QVariant, which is like a universal box in which we can store anything and pass inside setData();
    item->setData(Qt::UserRole, QVariant::fromValue(macro));

    ui->macroListWidget->setCurrentItem(item);
}

void MacroManagerWidget::on_actionListWidget_itemDoubleClicked(QListWidgetItem *item)
{
    if (!item || !currentMacro) return;

    QSharedPointer<Action> actionToEdit = item->data(Qt::UserRole).value<QSharedPointer<Action>>();
    if (!actionToEdit) return;

    AddActionDialog dialog(this);
    dialog.setAction(actionToEdit);

    if (dialog.exec() == QDialog::Accepted) {
        dialog.getAction();
        item->setText(actionToEdit->description());
        // updateActionList();
        emit manager->macroEdited(currentMacro);

        qDebug() << "Action edited successfully.";
    } else {
        qDebug() << "Action editing cancelled.";
    }
}

void MacroManagerWidget::on_addMacroButton_clicked()
{
    QSharedPointer<Macro> macro = QSharedPointer<Macro>::create();
    macro->name = "New Macro";

    manager->addMacro(macro);
}

void MacroManagerWidget::on_macroListWidget_currentItemChanged(QListWidgetItem *current, QListWidgetItem *previous)
{
    Q_UNUSED(previous); // don't care about the last item

    if (current) {
        // Retrieve the pointer stored in onMacroAdded
        currentMacro = current->data(Qt::UserRole).value<QSharedPointer<Macro>>();
    } else {
        currentMacro.clear(); // Clear the pointer if nothing is selected
    }

    // Refresh the entire right side of the UI
    updateDetailPane();
}

void MacroManagerWidget::on_macroNameEdit_textChanged(const QString &text)
{
    // Update the C++ object and the list item text in real-time
    if (currentMacro && ui->macroListWidget->currentItem()) {
        currentMacro->name = text;
        ui->macroListWidget->currentItem()->setText(text);
        emit manager->macroEdited(currentMacro);
    }
}

void MacroManagerWidget::on_macroHotkeyEdit_keySequenceChanged(const QKeySequence &keySequence){
    if(currentMacro){
        currentMacro->shortcut = keySequence.toString(QKeySequence::NativeText);
        emit manager->macroEdited(currentMacro);
    }
}

void MacroManagerWidget::on_addActionButton_clicked()
{
    if (!currentMacro) return; // Safety check

    AddActionDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted)
    {
        QSharedPointer<Action> newAction = dialog.getAction();
        if (newAction) {
            currentMacro->addAction(newAction);
            updateActionList(); // Refresh the list
            emit manager->macroEdited(currentMacro);
        }
    }
}

void MacroManagerWidget::on_generateAiMacroButton_clicked()
{
    AIGeneratorDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        QString prompt = dialog.getPrompt();
        if (!prompt.isEmpty()) {
            if (!aiManager->generateMacro(prompt)) {
                QMessageBox::warning(this, "API Key Missing", "Please add your Gemini API Key in the Settings tab.");
            } else {
                ui->generateAiMacroButton->setText("Generating...");
                ui->generateAiMacroButton->setEnabled(false);
            }
        }
    }
}

void MacroManagerWidget::onAiMacroGenerated(QSharedPointer<Macro> macro)
{
    ui->generateAiMacroButton->setText("Generate with AI ✨");
    ui->generateAiMacroButton->setEnabled(true);

    if (macro) {
        // Automatically add the generated macro to the manager
        manager->addMacro(macro);
        
        // Select it in the list (onMacroAdded will have already created the item)
        // Let's just find the last item and select it
        ui->macroListWidget->setCurrentRow(ui->macroListWidget->count() - 1);
        
        QMessageBox::information(this, "AI Macro Generated", "The AI has generated a macro for you! Please review the actions, update any file paths if necessary, and assign a hotkey.");
    }
}

void MacroManagerWidget::onAiGenerationFailed(const QString &errorMsg)
{
    ui->generateAiMacroButton->setText("Generate with AI ✨");
    ui->generateAiMacroButton->setEnabled(true);
    QMessageBox::critical(this, "AI Generation Failed", "Failed to generate macro:\n" + errorMsg);
}

void MacroManagerWidget::on_recordMacroButton_clicked()
{
    if (!macroRecorder->isRecording()) {
        macroRecorder->startRecording();
        ui->recordMacroButton->setText("Stop Recording ⏹");
        ui->recordMacroButton->setStyleSheet("background-color: #c42b1c; color: white; font-weight: bold;");
    } else {
        const QList<QSharedPointer<Action>> recorded = macroRecorder->stopRecording();
        ui->recordMacroButton->setText("Record Macro 🔴");
        ui->recordMacroButton->setStyleSheet(QString());

        if (recorded.isEmpty()) {
            QMessageBox::information(this, "Macro Recorder", "No external keystrokes or app switches were recorded.");
            return;
        }

        if (!currentMacro) {
            auto newMacro = QSharedPointer<Macro>::create();
            newMacro->name = "Recorded Macro";
            for (const auto &act : recorded) {
                newMacro->addAction(act);
            }
            manager->addMacro(newMacro);
        } else {
            for (const auto &act : recorded) {
                currentMacro->addAction(act);
            }
            updateActionList();
            emit manager->macroEdited(currentMacro);
        }
    }
}

void MacroManagerWidget::on_executeMacroButton_clicked()
{
    if (currentMacro) {
        currentMacro->execute();
    }
}

void MacroManagerWidget::on_removeMacroButton_clicked()
{

    QListWidgetItem* currentItem = ui->macroListWidget->currentItem();
    if (!currentItem) return; // Nothing selected

    // Get the macro pointer from the item
    QSharedPointer<Macro> macro = currentItem->data(Qt::UserRole).value<QSharedPointer<Macro>>();

    if (macro) {
        manager->removeMacro(macro);
    }
}

void MacroManagerWidget::on_removeActionButton_clicked()
{

    if (!currentMacro) return;

    int currentRow = ui->actionListWidget->currentRow();
    if (currentRow < 0) return;

    QListWidgetItem* item = ui->actionListWidget->item(currentRow);
    QSharedPointer<Action> action = item->data(Qt::UserRole).value<QSharedPointer<Action>>();

    if (action) {
        currentMacro->removeAction(action);
        delete ui->actionListWidget->takeItem(currentRow);
        emit manager->macroEdited(currentMacro);
    }
}

void MacroManagerWidget::onMacroRemoved(QSharedPointer<Macro> macro)
{
    // Find the item in the list that matches this macro pointer
    for (int i = 0; i < ui->macroListWidget->count(); ++i)
    {
        QListWidgetItem* item = ui->macroListWidget->item(i);
        QSharedPointer<Macro> itemMacro = item->data(Qt::UserRole).value<QSharedPointer<Macro>>();

        if (itemMacro == macro) {
            delete ui->macroListWidget->takeItem(i);
            break;
        }
    }
}


// Helper Functions

bool MacroManagerWidget::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == ui->macroHotkeyEdit) {
        if (event->type() == QEvent::FocusIn) {
            ui->macroHotkeyEdit->clear();
            HotkeyRecorder::instance()->startRecording();
        } else if (event->type() == QEvent::FocusOut) {
            HotkeyRecorder::instance()->stopRecording();
        }
    }
    return QWidget::eventFilter(watched, event);
}

void MacroManagerWidget::onSequenceRecorded(const QString &sequence)
{
    ui->macroHotkeyEdit->blockSignals(true);
    ui->macroHotkeyEdit->setKeySequence(QKeySequence::fromString(sequence));
    ui->macroHotkeyEdit->blockSignals(false);
    
    if (currentMacro) {
        currentMacro->shortcut = sequence;
        emit manager->macroEdited(currentMacro);
    }
    
    HotkeyRecorder::instance()->stopRecording();
    ui->macroHotkeyEdit->clearFocus();
}

void MacroManagerWidget::updateDetailPane()
{
    if (!currentMacro) {
        // No macro selected: disable panel and clear fields
        ui->rightPanel->setEnabled(false);
        ui->macroNameEdit->clear();
        ui->macroHotkeyEdit->clear();
        ui->actionListWidget->clear();
        ui->hotkeyErrorLabel->clear();
    } else {
        // A macro is selected: enable panel and fill fields
        ui->rightPanel->setEnabled(true);
        ui->macroNameEdit->setText(currentMacro->name);

        ui->macroHotkeyEdit->blockSignals(true); // to solve a bug where just updating the detailsPane re-registers a macro
        ui->macroHotkeyEdit->setKeySequence(QKeySequence::fromString(currentMacro->shortcut));
        ui->macroHotkeyEdit->blockSignals(false);

        updateActionList();
        ui->hotkeyErrorLabel->clear();
    }

}

void MacroManagerWidget::updateActionList()
{
    ui->actionListWidget->clear();
    if (currentMacro) {
        for (const auto& action : currentMacro->actions) {
            // ui->actionListWidget->addItem(action->description());
            // We'll also need to store the Action pointer in this list's items
            // to make 'remove' work later.
            QListWidgetItem* item = new QListWidgetItem(action->description());
            item->setData(Qt::UserRole, QVariant::fromValue(action));
            ui->actionListWidget->addItem(item);
        }
    }
}

MacroManagerWidget::~MacroManagerWidget()
{
    delete ui;
}
