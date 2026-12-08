#include "textexpanderwidget.h"
#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
bool showSnippetDialog(QWidget *parent, TextSnippet &snippet, bool isNew)
{
    QDialog dlg(parent);
    dlg.setWindowTitle(isNew ? QStringLiteral("Add Text Snippet") : QStringLiteral("Edit Text Snippet"));
    dlg.resize(420, 280);
    QFormLayout *form = new QFormLayout(&dlg);

    QLineEdit *triggerEdit = new QLineEdit(snippet.trigger, &dlg);
    triggerEdit->setPlaceholderText(QStringLiteral(";email"));

    QPlainTextEdit *replacementEdit = new QPlainTextEdit(snippet.replacement, &dlg);
    replacementEdit->setPlaceholderText(QStringLiteral("Supports {{date}}, {{time}}, {{clipboard}}"));

    QCheckBox *enabledCheck = new QCheckBox(QStringLiteral("Snippet Enabled"), &dlg);
    enabledCheck->setChecked(snippet.enabled);

    form->addRow(QStringLiteral("Trigger:"), triggerEdit);
    form->addRow(QStringLiteral("Replacement:"), replacementEdit);
    form->addRow(QString(), enabledCheck);

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    form->addRow(buttons);

    if (dlg.exec() != QDialog::Accepted || triggerEdit->text().trimmed().isEmpty()) {
        return false;
    }

    snippet.trigger = triggerEdit->text().trimmed();
    snippet.replacement = replacementEdit->toPlainText();
    snippet.enabled = enabledCheck->isChecked();
    return true;
}
}

TextExpanderWidget::TextExpanderWidget(TextExpanderManager *manager, const ModuleInfo &info, QWidget *parent)
    : QWidget(parent)
    , m_manager(manager)
{
    setupUi(info);
    refreshList();
    connect(m_manager, &TextExpanderManager::snippetsChanged, this, &TextExpanderWidget::refreshList);
}

void TextExpanderWidget::setupUi(const ModuleInfo &info)
{
    QVBoxLayout *root = new QVBoxLayout(this);

    QLabel *titleLabel = new QLabel(info.name, this);
    QFont titleFont = titleLabel->font();
    titleFont.setPointSize(12);
    titleFont.setBold(true);
    titleLabel->setFont(titleFont);
    root->addWidget(titleLabel);

    QLabel *descLabel = new QLabel(info.description, this);
    descLabel->setWordWrap(true);
    root->addWidget(descLabel);

    m_enableCheck = new QCheckBox(QStringLiteral("Enable system-wide Text Expander"), this);
    m_enableCheck->setChecked(m_manager->isEnabled());
    root->addWidget(m_enableCheck);

    QLabel *hintLabel = new QLabel(
        QStringLiteral("Type any trigger (e.g. ;date, ;time, ;clip, ;sig) in any app to auto-expand. Supports {{clipboard}}, {{date}}, {{time}}."),
        this);
    hintLabel->setWordWrap(true);
    root->addWidget(hintLabel);

    m_listWidget = new QListWidget(this);
    root->addWidget(m_listWidget, 1);

    QHBoxLayout *btnRow = new QHBoxLayout();
    QPushButton *addBtn = new QPushButton(QStringLiteral("Add Snippet"), this);
    QPushButton *editBtn = new QPushButton(QStringLiteral("Edit"), this);
    QPushButton *removeBtn = new QPushButton(QStringLiteral("Remove"), this);
    btnRow->addWidget(addBtn);
    btnRow->addWidget(editBtn);
    btnRow->addWidget(removeBtn);
    btnRow->addStretch();
    root->addLayout(btnRow);

    connect(m_enableCheck, &QCheckBox::toggled, m_manager, &TextExpanderManager::setEnabled);
    connect(addBtn, &QPushButton::clicked, this, &TextExpanderWidget::onAddSnippet);
    connect(editBtn, &QPushButton::clicked, this, &TextExpanderWidget::onEditSnippet);
    connect(removeBtn, &QPushButton::clicked, this, &TextExpanderWidget::onRemoveSnippet);
    connect(m_listWidget, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *) { onEditSnippet(); });
}

void TextExpanderWidget::refreshList()
{
    m_listWidget->clear();
    for (const TextSnippet &s : m_manager->getSnippets()) {
        QString preview = s.replacement.simplified();
        if (preview.length() > 60) {
            preview = preview.left(60) + QStringLiteral("...");
        }
        const QString status = s.enabled ? QString() : QStringLiteral("[Disabled] ");
        QListWidgetItem *item = new QListWidgetItem(
            QStringLiteral("%1%2  →  %3").arg(status, s.trigger, preview), m_listWidget);
        item->setData(Qt::UserRole, s.id);
    }
}

void TextExpanderWidget::onAddSnippet()
{
    TextSnippet s;
    if (showSnippetDialog(this, s, true)) {
        m_manager->addOrUpdateSnippet(s);
    }
}

void TextExpanderWidget::onEditSnippet()
{
    QListWidgetItem *item = m_listWidget->currentItem();
    if (!item) return;
    const QString id = item->data(Qt::UserRole).toString();
    for (TextSnippet s : m_manager->getSnippets()) {
        if (s.id == id) {
            if (showSnippetDialog(this, s, false)) {
                m_manager->addOrUpdateSnippet(s);
            }
            break;
        }
    }
}

void TextExpanderWidget::onRemoveSnippet()
{
    QListWidgetItem *item = m_listWidget->currentItem();
    if (!item) return;
    m_manager->removeSnippet(item->data(Qt::UserRole).toString());
}
