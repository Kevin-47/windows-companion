// Author: kevingeorge
#include "clipboardsyncwidget.h"
#include "ui_clipboardsyncwidget.h"
#include "clipboardsyncmanager.h"
#include "AppController/appcontroller.h"
#include "AI/aimanager.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QComboBox>
#include <QLabel>
#include <QGuiApplication>
#include <QClipboard>
#include <QIcon>
#include <QPixmap>

ClipboardSyncWidget::ClipboardSyncWidget(AppController* controller,
                                         ClipboardSyncManager* manager,
                                         const ModuleInfo& info,
                                         QWidget *parent) :
    QWidget(parent),
    ui(new Ui::ClipboardSyncWidget),
    manager(manager),
    controller(controller),
    aiManager(new AIManager(this))
{
    ui->setupUi(this);

    ui->titleLabel->setText(info.name);
    ui->descriptionLabel->setText(info.description);

    if (controller) {
        ui->enableClipboardSyncCheckbox->setChecked(controller->isClipboardSyncEnabled());
        connect(ui->enableClipboardSyncCheckbox, &QCheckBox::toggled,
                controller, &AppController::setClipboardSyncEnabled);
    } else {
        ui->enableClipboardSyncCheckbox->setEnabled(false);
    }

    setupHistoryUi();

    if (manager && manager->getHistoryStore()) {
        connect(manager->getHistoryStore(), &ClipboardHistoryStore::historyChanged,
                this, &ClipboardSyncWidget::onHistoryChanged);
    }

    connect(aiManager, &AIManager::textTransformed, this, &ClipboardSyncWidget::onAiTextTransformed);
    connect(aiManager, &AIManager::textTransformFailed, this, &ClipboardSyncWidget::onAiTextTransformFailed);

    refreshHistoryList();
}

ClipboardSyncWidget::~ClipboardSyncWidget()
{
    delete ui;
}

void ClipboardSyncWidget::setupHistoryUi()
{
    QVBoxLayout *rootLayout = qobject_cast<QVBoxLayout*>(layout());
    if (!rootLayout) {
        return;
    }

    QGroupBox *historyGroup = new QGroupBox("Clipboard History & AI Actions", this);
    QVBoxLayout *historyLayout = new QVBoxLayout(historyGroup);

    searchEdit = new QLineEdit(historyGroup);
    searchEdit->setPlaceholderText("Search clipboard history...");
    historyLayout->addWidget(searchEdit);

    historyList = new QListWidget(historyGroup);
    historyList->setMinimumHeight(180);
    historyList->setIconSize(QSize(32, 32));
    historyLayout->addWidget(historyList);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    copyButton = new QPushButton("Copy", historyGroup);
    pinButton = new QPushButton("Pin / Unpin", historyGroup);
    deleteButton = new QPushButton("Delete", historyGroup);
    clearButton = new QPushButton("Clear Unpinned", historyGroup);
    btnLayout->addWidget(copyButton);
    btnLayout->addWidget(pinButton);
    btnLayout->addWidget(deleteButton);
    btnLayout->addWidget(clearButton);
    historyLayout->addLayout(btnLayout);

    QHBoxLayout *aiLayout = new QHBoxLayout();
    aiActionCombo = new QComboBox(historyGroup);
    aiActionCombo->addItem("Summarize", "Summarize this text concisely.");
    aiActionCombo->addItem("Fix Grammar", "Fix grammar, spelling, and punctuation while preserving meaning.");
    aiActionCombo->addItem("Format JSON / Code", "Cleanly format and indent this JSON or code snippet.");
    aiActionCombo->addItem("Translate to English", "Translate this text into natural English.");
    aiActionCombo->addItem("Make Concise", "Rewrite this text to be shorter and clearer.");
    runAiButton = new QPushButton("Run AI Action", historyGroup);
    aiLayout->addWidget(aiActionCombo, 1);
    aiLayout->addWidget(runAiButton);
    historyLayout->addLayout(aiLayout);

    statusLabel = new QLabel(historyGroup);
    statusLabel->setWordWrap(true);
    historyLayout->addWidget(statusLabel);

    // Insert before the bottom vertical spacer if present
    int insertIdx = qMax(0, rootLayout->count() - 1);
    rootLayout->insertWidget(insertIdx, historyGroup);

    connect(searchEdit, &QLineEdit::textChanged, this, &ClipboardSyncWidget::onSearchTextChanged);
    connect(historyList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem*) { onCopyClicked(); });
    connect(copyButton, &QPushButton::clicked, this, &ClipboardSyncWidget::onCopyClicked);
    connect(pinButton, &QPushButton::clicked, this, &ClipboardSyncWidget::onPinClicked);
    connect(deleteButton, &QPushButton::clicked, this, &ClipboardSyncWidget::onDeleteClicked);
    connect(clearButton, &QPushButton::clicked, this, &ClipboardSyncWidget::onClearUnpinnedClicked);
    connect(runAiButton, &QPushButton::clicked, this, &ClipboardSyncWidget::onRunAiClicked);
}

void ClipboardSyncWidget::refreshHistoryList()
{
    if (!historyList || !manager || !manager->getHistoryStore()) {
        return;
    }

    const QString query = searchEdit ? searchEdit->text() : QString();
    currentItems = manager->getHistoryStore()->getItems(query, 200);
    historyList->clear();

    for (const auto &item : currentItems) {
        QString preview = item.content;
        preview.replace('\n', ' ');
        if (preview.length() > 90) {
            preview = preview.left(90) + QStringLiteral("...");
        }
        const QString pinPrefix = item.pinned ? QStringLiteral("[PIN] ") : QString();
        const QString label = QStringLiteral("%1[%2] %3").arg(pinPrefix, item.source.toUpper(), preview);

        QListWidgetItem *listItem = new QListWidgetItem(label);
        if (item.contentType == QLatin1String("image") && !item.imageData.isEmpty()) {
            QPixmap pix;
            pix.loadFromData(item.imageData, "PNG");
            if (!pix.isNull()) {
                listItem->setIcon(QIcon(pix.scaled(32, 32, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
            }
        }
        historyList->addItem(listItem);
    }
}

int ClipboardSyncWidget::selectedItemIndex() const
{
    if (!historyList) {
        return -1;
    }
    int row = historyList->currentRow();
    if (row < 0 || row >= currentItems.size()) {
        return -1;
    }
    return row;
}

void ClipboardSyncWidget::on_enableClipboardSyncCheckbox_toggled(bool checked)
{
    qDebug() << "Clipboard Sync Enable toggled:" << checked;
}

void ClipboardSyncWidget::onSearchTextChanged(const QString &)
{
    refreshHistoryList();
}

void ClipboardSyncWidget::onHistoryChanged()
{
    refreshHistoryList();
}

void ClipboardSyncWidget::onCopyClicked()
{
    int idx = selectedItemIndex();
    if (idx < 0) return;

    const auto &item = currentItems.at(idx);
    QClipboard *clipboard = QGuiApplication::clipboard();
    if (item.contentType == QLatin1String("image") && !item.imageData.isEmpty()) {
        QImage img;
        img.loadFromData(item.imageData, "PNG");
        if (!img.isNull()) {
            clipboard->setImage(img);
            statusLabel->setText("Image copied to clipboard.");
        }
    } else {
        clipboard->setText(item.content);
        statusLabel->setText("Text copied to clipboard.");
    }
}

void ClipboardSyncWidget::onPinClicked()
{
    int idx = selectedItemIndex();
    if (idx < 0 || !manager || !manager->getHistoryStore()) return;
    manager->getHistoryStore()->togglePin(currentItems.at(idx).id);
}

void ClipboardSyncWidget::onDeleteClicked()
{
    int idx = selectedItemIndex();
    if (idx < 0 || !manager || !manager->getHistoryStore()) return;
    manager->getHistoryStore()->deleteItem(currentItems.at(idx).id);
}

void ClipboardSyncWidget::onClearUnpinnedClicked()
{
    if (!manager || !manager->getHistoryStore()) return;
    manager->getHistoryStore()->clearUnpinned();
    statusLabel->setText("Cleared unpinned clipboard history.");
}

void ClipboardSyncWidget::onRunAiClicked()
{
    int idx = selectedItemIndex();
    if (idx < 0) {
        statusLabel->setText("Select a text item from history first.");
        return;
    }

    const auto &item = currentItems.at(idx);
    if (item.contentType != QLatin1String("text")) {
        statusLabel->setText("AI actions only apply to text items.");
        return;
    }

    const QString instruction = aiActionCombo->currentData().toString();
    if (!aiManager->transformText(item.content, instruction)) {
        statusLabel->setText("Missing Gemini API key (configure it in Settings) or empty text.");
        return;
    }

    runAiButton->setEnabled(false);
    statusLabel->setText("Running AI action...");
}

void ClipboardSyncWidget::onAiTextTransformed(const QString &result)
{
    runAiButton->setEnabled(true);
    if (manager) {
        manager->updateClipboardText(result, QStringLiteral("ai"));
    }
    QGuiApplication::clipboard()->setText(result);
    statusLabel->setText("AI result copied to clipboard and saved to history.");
}

void ClipboardSyncWidget::onAiTextTransformFailed(const QString &error)
{
    runAiButton->setEnabled(true);
    statusLabel->setText("AI action failed: " + error);
}
