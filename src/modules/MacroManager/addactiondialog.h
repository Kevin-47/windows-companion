#ifndef ADDACTIONDIALOG_H
#define ADDACTIONDIALOG_H

#include <QDialog>
#include <QSharedPointer>
#include "Actions/action.h"

#include "Actions/openappaction.h"
#include "Actions/openurlaction.h"
#include "Actions/typekeystrokeaction.h"
#include "Actions/openvscodefolderaction.h"
#include "Actions/ifapprunningaction.h"
#include "Actions/loopaction.h"
#include "Actions/clipboardvariableaction.h"
#include "Actions/runscriptaction.h"

class QLineEdit;
class QComboBox;
class QSpinBox;
class QPlainTextEdit;
class QCheckBox;
class QListWidget;

namespace Ui {
class AddActionDialog;
}

class AddActionDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AddActionDialog(QWidget *parent = nullptr);
    ~AddActionDialog();

    QSharedPointer<Action> getAction() const;
    void setAction(QSharedPointer<Action> actionToEdit);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void on_browseAppButton_clicked();
    void on_browseVSCodeFolderButton_clicked();
    void on_browseFolderButton_clicked();

private:
    Ui::AddActionDialog *ui;
    QSharedPointer<Action> editingAction = nullptr;

    // Programmatic UI widgets for Phase 3 action types
    QLineEdit *m_ifProcessEdit = nullptr;
    QListWidget *m_ifThenList = nullptr;
    QListWidget *m_ifElseList = nullptr;
    QList<QSharedPointer<Action>> m_ifThenActions;
    QList<QSharedPointer<Action>> m_ifElseActions;

    QSpinBox *m_loopCountSpin = nullptr;
    QListWidget *m_loopActionsList = nullptr;
    QList<QSharedPointer<Action>> m_loopActions;

    QComboBox *m_clipModeCombo = nullptr;
    QLineEdit *m_clipValueEdit = nullptr;

    QComboBox *m_scriptLangCombo = nullptr;
    QPlainTextEdit *m_scriptEdit = nullptr;
    QCheckBox *m_scriptSilentCheck = nullptr;
    QCheckBox *m_scriptCopyOutCheck = nullptr;

    void setupPhase3ActionPages();
    void refreshActionListWidget(QListWidget *listWidget, const QList<QSharedPointer<Action>> &actions);
};

#endif // ADDACTIONDIALOG_H
