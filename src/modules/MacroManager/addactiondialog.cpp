#include "addactiondialog.h"
#include "ui_addactiondialog.h"
#include "Actions/openappaction.h"
#include "Actions/openurlaction.h"
#include "Actions/typekeystrokeaction.h"
#include "Actions/openvscodefolderaction.h"
#include "Actions/openfolderaction.h"
#include "Actions/runcommandaction.h"
#include "Actions/delayaction.h"
#include <QFileDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QSpinBox>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QCheckBox>
#include <QListWidget>
#include <QPushButton>
#include <QCompleter>
#include <QFileIconProvider>
#include "../../core/Utils/appdiscoverymanager.h"

AddActionDialog::AddActionDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::AddActionDialog)
{
    ui->setupUi(this);

    ui->actionTypeCombo->addItems({"Open App",
                                   "Open URL",
                                   "Type Keystroke",
                                   "Open Folder in VS Code",
                                   "Open Folder",
                                   "Run Command",
                                   "Delay",
                                   "If App Running",
                                   "Loop",
                                   "Clipboard Variable",
                                   "Run Script"
    });

    // Create Delay Action UI programmatically (index 6)
    QWidget* delayWidget = new QWidget(this);
    QVBoxLayout* delayLayout = new QVBoxLayout(delayWidget);
    QLabel* delayLabel = new QLabel("Delay Duration (milliseconds):", delayWidget);
    QSpinBox* delaySpinBox = new QSpinBox(delayWidget);
    delaySpinBox->setObjectName("delaySpinBox"); // Give it a name to find it later
    delaySpinBox->setRange(1, 300000); // Up to 5 minutes
    delaySpinBox->setValue(1000); // Default 1 second
    delayLayout->addWidget(delayLabel);
    delayLayout->addWidget(delaySpinBox);
    delayLayout->addStretch();
    ui->stackedWidget->addWidget(delayWidget);

    setupPhase3ActionPages();

    connect(ui->actionTypeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), ui->stackedWidget, &QStackedWidget::setCurrentIndex);
    ui->stackedWidget->setCurrentIndex(0);

    // Initialize App Auto-Detector
    AppDiscoveryManager::instance()->scanInstalledApps();
    QMap<QString, QString> apps = AppDiscoveryManager::instance()->getInstalledApps();
    QStringList appNames = apps.keys();
    appNames.sort();
    
    QFileIconProvider iconProvider;
    for (const QString& name : appNames) {
        QString path = apps.value(name);
        QFileInfo fileInfo(path);
        // Fallback to default executable icon if it fails to extract
        QIcon icon = iconProvider.icon(fileInfo);
        if (icon.isNull()) {
            icon = iconProvider.icon(QFileIconProvider::Computer);
        }
        ui->appPathEdit->addItem(icon, name);
    }
    
    // Allow users to search by typing
    ui->appPathEdit->setInsertPolicy(QComboBox::NoInsert);
    ui->appPathEdit->completer()->setFilterMode(Qt::MatchContains);
    ui->appPathEdit->completer()->setCaseSensitivity(Qt::CaseInsensitive);

    // Make clicking the text area open the dropdown
    if (ui->appPathEdit->lineEdit()) {
        ui->appPathEdit->lineEdit()->installEventFilter(this);
    }
}

bool AddActionDialog::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == ui->appPathEdit->lineEdit() && event->type() == QEvent::MouseButtonPress) {
        ui->appPathEdit->showPopup();
    }
    return QDialog::eventFilter(watched, event);
}

QSharedPointer<Action> AddActionDialog::getAction() const
{
    int index = ui->actionTypeCombo->currentIndex();
    QString actionType = ui->actionTypeCombo->itemText(index);

    if (editingAction) {
        qDebug() << "edit ho rhi hai action";
        // Use qSharedPointerDynamicCast to check the type and call the appropriate setter
        if (actionType == "Open App") {
            auto openApp = qSharedPointerDynamicCast<OpenAppAction>(editingAction);
            QString pathOrName = ui->appPathEdit->currentText();
            if (openApp && !pathOrName.isEmpty()) {
                QMap<QString, QString> apps = AppDiscoveryManager::instance()->getInstalledApps();
                if (apps.contains(pathOrName)) {
                    pathOrName = apps.value(pathOrName);
                }
                openApp->setPath(pathOrName);
            } else { return nullptr; }
        } else if (actionType == "Open URL") {
            auto openUrl = qSharedPointerDynamicCast<OpenURLAction>(editingAction);
            QString url = ui->urlEdit->text();
            if (openUrl && !url.isEmpty()) {
                // Add http:// prefix if missing
                if (!url.startsWith("http://") && !url.startsWith("https://")) {
                    url = "http://" + url;
                }
                openUrl->setUrl(url);
            } else { return nullptr; }
        } else if (actionType == "Type Keystroke") {
            auto typeKey = qSharedPointerDynamicCast<TypeKeystrokeAction>(editingAction);
            QString text = ui->keystrokeEdit->text();
            if (typeKey && !text.isEmpty()) {
                typeKey->setText(text);
            } else { return nullptr; }
        } else if (actionType == "Open Folder in VS Code") {
            auto openVSCode = qSharedPointerDynamicCast<OpenVSCodeFolderAction>(editingAction);
            QString path = ui->vsCodeFolderPathEdit->text();
            if (openVSCode && !path.isEmpty()) {
                openVSCode->setPath(path);
            } else { return nullptr; }
        } else if (actionType == "Open Folder") {
            auto openFolder = qSharedPointerDynamicCast<OpenFolderAction>(editingAction);
            QString path = ui->folderPathEdit->text();
            if (openFolder && !path.isEmpty()) { openFolder->setPath(path); }
            else { return nullptr; }
        } else if (actionType == "Run Command") {
            auto runCmd = qSharedPointerDynamicCast<RunCommandAction>(editingAction);
            QString cmd = ui->commandLineEdit->text();
            if (runCmd && !cmd.isEmpty()) { runCmd->setCommand(cmd); }
            else { return nullptr; }
        } else if (actionType == "Delay") {
            auto delayAct = qSharedPointerDynamicCast<DelayAction>(editingAction);
            QSpinBox* spinBox = ui->stackedWidget->findChild<QSpinBox*>("delaySpinBox");
            if (delayAct && spinBox) {
                delayAct->setDelayMs(spinBox->value());
            } else { return nullptr; }
        } else if (actionType == "If App Running") {
            auto ifAct = qSharedPointerDynamicCast<IfAppRunningAction>(editingAction);
            const QString proc = m_ifProcessEdit ? m_ifProcessEdit->text().trimmed() : QString();
            if (ifAct && !proc.isEmpty()) {
                ifAct->setProcessName(proc);
                ifAct->setThenActions(m_ifThenActions);
                ifAct->setElseActions(m_ifElseActions);
            } else { return nullptr; }
        } else if (actionType == "Loop") {
            auto loopAct = qSharedPointerDynamicCast<LoopAction>(editingAction);
            if (loopAct && m_loopCountSpin) {
                loopAct->setCount(m_loopCountSpin->value());
                loopAct->setActions(m_loopActions);
            } else { return nullptr; }
        } else if (actionType == "Clipboard Variable") {
            auto clipAct = qSharedPointerDynamicCast<ClipboardVariableAction>(editingAction);
            if (clipAct && m_clipModeCombo && m_clipValueEdit) {
                clipAct->setMode(m_clipModeCombo->currentData().toString());
                clipAct->setValue(m_clipValueEdit->text());
            } else { return nullptr; }
        } else if (actionType == "Run Script") {
            auto scriptAct = qSharedPointerDynamicCast<RunScriptAction>(editingAction);
            const QString code = m_scriptEdit ? m_scriptEdit->toPlainText() : QString();
            if (scriptAct && !code.trimmed().isEmpty()) {
                scriptAct->setLanguage(m_scriptLangCombo->currentData().toString());
                scriptAct->setScript(code);
                scriptAct->setRunSilently(m_scriptSilentCheck->isChecked());
                scriptAct->setCopyOutputToClipboard(m_scriptCopyOutCheck->isChecked());
            } else { return nullptr; }
        } else {
            qWarning() << "getAction (Edit Mode): Unknown action type!";
            return nullptr; // Unknown type during edit
        }

        return editingAction; // Return the MODIFIED existing action pointer

    } else {

        if (actionType == "Open App") {
            QString pathOrName = ui->appPathEdit->currentText();
            if(!pathOrName.isEmpty()) {
                QMap<QString, QString> apps = AppDiscoveryManager::instance()->getInstalledApps();
                if (apps.contains(pathOrName)) {
                    pathOrName = apps.value(pathOrName);
                }
                return QSharedPointer<OpenAppAction>::create(pathOrName);
            }
        } else if (actionType == "Open URL") {
            QString url = ui->urlEdit->text();
            if (url.isEmpty()) return nullptr;
            if (!url.startsWith("http://") && !url.startsWith("https://")) {
                url = "http://" + url;
            }
            return QSharedPointer<OpenURLAction>::create(url);
        } else if (actionType == "Type Keystroke") {
            QString text = ui->keystrokeEdit->text();
            if (text.isEmpty()) return nullptr;
            return QSharedPointer<TypeKeystrokeAction>::create(text);
        } else if (actionType == "Open Folder in VS Code") {
            QString path = ui->vsCodeFolderPathEdit->text();
            if (path.isEmpty()) return nullptr;
            return QSharedPointer<OpenVSCodeFolderAction>::create(path);
        } else if (actionType == "Open Folder") {
            QString path = ui->folderPathEdit->text();
            if (path.isEmpty()) return nullptr;
            return QSharedPointer<OpenFolderAction>::create(path);
        } else if (actionType == "Run Command") {
            QString cmd = ui->commandLineEdit->text();
            if (cmd.isEmpty()) return nullptr;
            return QSharedPointer<RunCommandAction>::create(cmd);
        } else if (actionType == "Delay") {
            QSpinBox* spinBox = ui->stackedWidget->findChild<QSpinBox*>("delaySpinBox");
            if (spinBox) {
                return QSharedPointer<DelayAction>::create(spinBox->value());
            }
            return nullptr;
        } else if (actionType == "If App Running") {
            const QString proc = m_ifProcessEdit ? m_ifProcessEdit->text().trimmed() : QString();
            if (proc.isEmpty()) return nullptr;
            return QSharedPointer<IfAppRunningAction>::create(proc, m_ifThenActions, m_ifElseActions);
        } else if (actionType == "Loop") {
            if (!m_loopCountSpin) return nullptr;
            return QSharedPointer<LoopAction>::create(m_loopCountSpin->value(), m_loopActions);
        } else if (actionType == "Clipboard Variable") {
            if (!m_clipModeCombo || !m_clipValueEdit) return nullptr;
            return QSharedPointer<ClipboardVariableAction>::create(
                m_clipModeCombo->currentData().toString(),
                m_clipValueEdit->text());
        } else if (actionType == "Run Script") {
            const QString code = m_scriptEdit ? m_scriptEdit->toPlainText() : QString();
            if (code.trimmed().isEmpty()) return nullptr;
            return QSharedPointer<RunScriptAction>::create(
                m_scriptLangCombo->currentData().toString(),
                code,
                m_scriptSilentCheck->isChecked(),
                m_scriptCopyOutCheck->isChecked());
        } else {
            qWarning() << "getAction (Create Mode): Unknown action type!";
            return nullptr;
        }
    }

    return nullptr;
}

void AddActionDialog::setAction(QSharedPointer<Action> actionToEdit)
{
    if (!actionToEdit) {
        qWarning() << "setAction called with null actionToEdit.";
        editingAction = nullptr;
        // Optionally, reset UI to default "create new action" state if action is null
        ui->actionTypeCombo->setEnabled(true);
        ui->actionTypeCombo->setCurrentIndex(0);
        ui->appPathEdit->clear();
        ui->urlEdit->clear();
        ui->keystrokeEdit->clear();
        ui->vsCodeFolderPathEdit->clear();
        ui->folderPathEdit->clear();
        ui->commandLineEdit->clear();
        return;
    }

    editingAction = actionToEdit;

    // --- IMPORTANT: Clear all input fields first to prevent old values from showing ---
    ui->appPathEdit->setCurrentText(""); // DO NOT use clear() on QComboBox, it deletes all items!
    ui->urlEdit->clear();
    ui->keystrokeEdit->clear();
    ui->vsCodeFolderPathEdit->clear();
    ui->folderPathEdit->clear();
    ui->commandLineEdit->clear();
    QSpinBox* spinBox = ui->stackedWidget->findChild<QSpinBox*>("delaySpinBox");
    if (spinBox) spinBox->setValue(1000);

    // qWarning() << "setAction received action of type:" << actionToEdit->description(); // Debugging

    // --- Set combo box and stacked widget, then populate fields ---
    if (auto openApp = qSharedPointerDynamicCast<OpenAppAction>(actionToEdit)) {
        ui->actionTypeCombo->setCurrentText("Open App");
        ui->stackedWidget->setCurrentIndex(0);
        QString path = openApp->getPath();
        QString appName = AppDiscoveryManager::instance()->getInstalledApps().key(path);
        if (!appName.isEmpty()) {
            ui->appPathEdit->setCurrentText(appName);
        } else {
            ui->appPathEdit->setCurrentText(path);
        }
    } else if (auto openUrl = qSharedPointerDynamicCast<OpenURLAction>(actionToEdit)) {
        ui->actionTypeCombo->setCurrentText("Open URL");
        ui->stackedWidget->setCurrentIndex(1);
        ui->urlEdit->setText(openUrl->getUrl());
    } else if (auto typeKey = qSharedPointerDynamicCast<TypeKeystrokeAction>(actionToEdit)) {
        ui->actionTypeCombo->setCurrentText("Type Keystroke");
        ui->stackedWidget->setCurrentIndex(2);
        ui->keystrokeEdit->setText(typeKey->getText());
    } else if (auto openVSCode = qSharedPointerDynamicCast<OpenVSCodeFolderAction>(actionToEdit)) {
        ui->actionTypeCombo->setCurrentText("Open Folder in VS Code");
        ui->stackedWidget->setCurrentIndex(3);
        ui->vsCodeFolderPathEdit->setText(openVSCode->getPath());
    } else if (auto openFolder = qSharedPointerDynamicCast<OpenFolderAction>(actionToEdit)) {
        ui->actionTypeCombo->setCurrentText("Open Folder");
        ui->stackedWidget->setCurrentIndex(4);
        ui->folderPathEdit->setText(openFolder->getPath());
    } else if (auto runCmd = qSharedPointerDynamicCast<RunCommandAction>(actionToEdit)) {
        ui->actionTypeCombo->setCurrentText("Run Command");
        ui->stackedWidget->setCurrentIndex(5);
        ui->commandLineEdit->setText(runCmd->getCommand());
    } else if (auto delayAct = qSharedPointerDynamicCast<DelayAction>(actionToEdit)) {
        ui->actionTypeCombo->setCurrentText("Delay");
        ui->stackedWidget->setCurrentIndex(6); // Delay widget index
        QSpinBox* spinBox = ui->stackedWidget->findChild<QSpinBox*>("delaySpinBox");
        if (spinBox) spinBox->setValue(delayAct->getDelayMs());
    } else if (auto ifAct = qSharedPointerDynamicCast<IfAppRunningAction>(actionToEdit)) {
        ui->actionTypeCombo->setCurrentText("If App Running");
        ui->stackedWidget->setCurrentIndex(7);
        if (m_ifProcessEdit) m_ifProcessEdit->setText(ifAct->getProcessName());
        m_ifThenActions = ifAct->getThenActions();
        m_ifElseActions = ifAct->getElseActions();
        refreshActionListWidget(m_ifThenList, m_ifThenActions);
        refreshActionListWidget(m_ifElseList, m_ifElseActions);
    } else if (auto loopAct = qSharedPointerDynamicCast<LoopAction>(actionToEdit)) {
        ui->actionTypeCombo->setCurrentText("Loop");
        ui->stackedWidget->setCurrentIndex(8);
        if (m_loopCountSpin) m_loopCountSpin->setValue(loopAct->getCount());
        m_loopActions = loopAct->getActions();
        refreshActionListWidget(m_loopActionsList, m_loopActions);
    } else if (auto clipAct = qSharedPointerDynamicCast<ClipboardVariableAction>(actionToEdit)) {
        ui->actionTypeCombo->setCurrentText("Clipboard Variable");
        ui->stackedWidget->setCurrentIndex(9);
        if (m_clipModeCombo) {
            int idx = m_clipModeCombo->findData(clipAct->getMode());
            if (idx >= 0) m_clipModeCombo->setCurrentIndex(idx);
        }
        if (m_clipValueEdit) m_clipValueEdit->setText(clipAct->getValue());
    } else if (auto scriptAct = qSharedPointerDynamicCast<RunScriptAction>(actionToEdit)) {
        ui->actionTypeCombo->setCurrentText("Run Script");
        ui->stackedWidget->setCurrentIndex(10);
        if (m_scriptLangCombo) {
            int idx = m_scriptLangCombo->findData(scriptAct->getLanguage());
            if (idx >= 0) m_scriptLangCombo->setCurrentIndex(idx);
        }
        if (m_scriptEdit) m_scriptEdit->setPlainText(scriptAct->getScript());
        if (m_scriptSilentCheck) m_scriptSilentCheck->setChecked(scriptAct->getRunSilently());
        if (m_scriptCopyOutCheck) m_scriptCopyOutCheck->setChecked(scriptAct->getCopyOutputToClipboard());
    } else {
        qWarning() << "AddActionDialog::setAction - Unknown action type for editing!";
        editingAction = nullptr;
        // Optionally reset UI to default state if type is unknown
        ui->actionTypeCombo->setEnabled(true);
        ui->actionTypeCombo->setCurrentIndex(0);
        return;
    }

    // Disable changing the type when editing a specific action
    ui->actionTypeCombo->setEnabled(false);
}

void AddActionDialog::on_browseAppButton_clicked()
{
    QString path = QFileDialog::getOpenFileName(this, "Select Application", "", "Executables (*.exe);;All Files (*.*)");
    if (!path.isEmpty()) {
        ui->appPathEdit->setCurrentText(path);
    }
}

void AddActionDialog::on_browseVSCodeFolderButton_clicked()
{
    QString dirPath = QFileDialog::getExistingDirectory(
        this,
        "Select Folder to Open in VS Code",
        QString(), // Start in default directory
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks
        );

    if (!dirPath.isEmpty()) {
        ui->vsCodeFolderPathEdit->setText(dirPath);
    }
}

void AddActionDialog::on_browseFolderButton_clicked()
{
    QString dirPath = QFileDialog::getExistingDirectory(
        this,
        "Select Folder",
        QString(),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks
        );
    if (!dirPath.isEmpty()) {
        ui->folderPathEdit->setText(dirPath);
    }
}

AddActionDialog::~AddActionDialog()
{
    delete ui;
}

void AddActionDialog::refreshActionListWidget(QListWidget *listWidget, const QList<QSharedPointer<Action>> &actions)
{
    if (!listWidget) return;
    listWidget->clear();
    for (const auto &act : actions) {
        if (act) {
            listWidget->addItem(act->description());
        }
    }
}

void AddActionDialog::setupPhase3ActionPages()
{
    // Index 7: If App Running
    QWidget *ifPage = new QWidget(this);
    QVBoxLayout *ifLayout = new QVBoxLayout(ifPage);
    ifLayout->addWidget(new QLabel("Process Name (e.g. chrome.exe, code.exe):", ifPage));
    m_ifProcessEdit = new QLineEdit(ifPage);
    m_ifProcessEdit->setPlaceholderText("chrome.exe");
    ifLayout->addWidget(m_ifProcessEdit);

    ifLayout->addWidget(new QLabel("Then Actions (when running):", ifPage));
    m_ifThenList = new QListWidget(ifPage);
    m_ifThenList->setMaximumHeight(90);
    ifLayout->addWidget(m_ifThenList);
    QHBoxLayout *thenBtnLayout = new QHBoxLayout();
    QPushButton *addThenBtn = new QPushButton("+ Add Then Action", ifPage);
    QPushButton *remThenBtn = new QPushButton("Remove", ifPage);
    thenBtnLayout->addWidget(addThenBtn);
    thenBtnLayout->addWidget(remThenBtn);
    ifLayout->addLayout(thenBtnLayout);

    ifLayout->addWidget(new QLabel("Else Actions (optional, when not running):", ifPage));
    m_ifElseList = new QListWidget(ifPage);
    m_ifElseList->setMaximumHeight(80);
    ifLayout->addWidget(m_ifElseList);
    QHBoxLayout *elseBtnLayout = new QHBoxLayout();
    QPushButton *addElseBtn = new QPushButton("+ Add Else Action", ifPage);
    QPushButton *remElseBtn = new QPushButton("Remove", ifPage);
    elseBtnLayout->addWidget(addElseBtn);
    elseBtnLayout->addWidget(remElseBtn);
    ifLayout->addLayout(elseBtnLayout);

    connect(addThenBtn, &QPushButton::clicked, this, [this]() {
        AddActionDialog dlg(this);
        if (dlg.exec() == QDialog::Accepted) {
            if (auto act = dlg.getAction()) {
                m_ifThenActions.append(act);
                refreshActionListWidget(m_ifThenList, m_ifThenActions);
            }
        }
    });
    connect(remThenBtn, &QPushButton::clicked, this, [this]() {
        int row = m_ifThenList->currentRow();
        if (row >= 0 && row < m_ifThenActions.size()) {
            m_ifThenActions.removeAt(row);
            refreshActionListWidget(m_ifThenList, m_ifThenActions);
        }
    });
    connect(addElseBtn, &QPushButton::clicked, this, [this]() {
        AddActionDialog dlg(this);
        if (dlg.exec() == QDialog::Accepted) {
            if (auto act = dlg.getAction()) {
                m_ifElseActions.append(act);
                refreshActionListWidget(m_ifElseList, m_ifElseActions);
            }
        }
    });
    connect(remElseBtn, &QPushButton::clicked, this, [this]() {
        int row = m_ifElseList->currentRow();
        if (row >= 0 && row < m_ifElseActions.size()) {
            m_ifElseActions.removeAt(row);
            refreshActionListWidget(m_ifElseList, m_ifElseActions);
        }
    });
    ui->stackedWidget->addWidget(ifPage);

    // Index 8: Loop
    QWidget *loopPage = new QWidget(this);
    QVBoxLayout *loopLayout = new QVBoxLayout(loopPage);
    loopLayout->addWidget(new QLabel("Repeat Count (1 - 1000):", loopPage));
    m_loopCountSpin = new QSpinBox(loopPage);
    m_loopCountSpin->setRange(1, 1000);
    m_loopCountSpin->setValue(3);
    loopLayout->addWidget(m_loopCountSpin);

    loopLayout->addWidget(new QLabel("Actions to Repeat:", loopPage));
    m_loopActionsList = new QListWidget(loopPage);
    loopLayout->addWidget(m_loopActionsList);
    QHBoxLayout *loopBtnLayout = new QHBoxLayout();
    QPushButton *addLoopBtn = new QPushButton("+ Add Action", loopPage);
    QPushButton *remLoopBtn = new QPushButton("Remove", loopPage);
    loopBtnLayout->addWidget(addLoopBtn);
    loopBtnLayout->addWidget(remLoopBtn);
    loopLayout->addLayout(loopBtnLayout);

    connect(addLoopBtn, &QPushButton::clicked, this, [this]() {
        AddActionDialog dlg(this);
        if (dlg.exec() == QDialog::Accepted) {
            if (auto act = dlg.getAction()) {
                m_loopActions.append(act);
                refreshActionListWidget(m_loopActionsList, m_loopActions);
            }
        }
    });
    connect(remLoopBtn, &QPushButton::clicked, this, [this]() {
        int row = m_loopActionsList->currentRow();
        if (row >= 0 && row < m_loopActions.size()) {
            m_loopActions.removeAt(row);
            refreshActionListWidget(m_loopActionsList, m_loopActions);
        }
    });
    ui->stackedWidget->addWidget(loopPage);

    // Index 9: Clipboard Variable
    QWidget *clipPage = new QWidget(this);
    QVBoxLayout *clipLayout = new QVBoxLayout(clipPage);
    clipLayout->addWidget(new QLabel("Clipboard Action Mode:", clipPage));
    m_clipModeCombo = new QComboBox(clipPage);
    m_clipModeCombo->addItem("Type Expanded Text", QStringLiteral("type"));
    m_clipModeCombo->addItem("Set Clipboard Text", QStringLiteral("set"));
    m_clipModeCombo->addItem("Append to Clipboard", QStringLiteral("append"));
    clipLayout->addWidget(m_clipModeCombo);

    clipLayout->addWidget(new QLabel("Template / Value (supports {{clipboard}}, {{date}}, {{time}}):", clipPage));
    m_clipValueEdit = new QLineEdit(clipPage);
    m_clipValueEdit->setText(QStringLiteral("{{clipboard}}"));
    clipLayout->addWidget(m_clipValueEdit);
    clipLayout->addStretch();
    ui->stackedWidget->addWidget(clipPage);

    // Index 10: Run Script
    QWidget *scriptPage = new QWidget(this);
    QVBoxLayout *scriptLayout = new QVBoxLayout(scriptPage);
    scriptLayout->addWidget(new QLabel("Script Language:", scriptPage));
    m_scriptLangCombo = new QComboBox(scriptPage);
    m_scriptLangCombo->addItem("PowerShell (.ps1)", QStringLiteral("powershell"));
    m_scriptLangCombo->addItem("Python (.py)", QStringLiteral("python"));
    scriptLayout->addWidget(m_scriptLangCombo);

    scriptLayout->addWidget(new QLabel("Script (supports {{clipboard}} and $env:COMPANION_CLIPBOARD / os.environ['COMPANION_CLIPBOARD']):", scriptPage));
    m_scriptEdit = new QPlainTextEdit(scriptPage);
    m_scriptEdit->setPlaceholderText("Write-Output \"Clipboard: $env:COMPANION_CLIPBOARD\"");
    scriptLayout->addWidget(m_scriptEdit);

    m_scriptSilentCheck = new QCheckBox("Run silently in background (no console window)", scriptPage);
    m_scriptSilentCheck->setChecked(true);
    m_scriptCopyOutCheck = new QCheckBox("Copy script stdout to clipboard", scriptPage);
    scriptLayout->addWidget(m_scriptSilentCheck);
    scriptLayout->addWidget(m_scriptCopyOutCheck);
    ui->stackedWidget->addWidget(scriptPage);
}
