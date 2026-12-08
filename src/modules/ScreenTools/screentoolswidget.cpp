#include "screentoolswidget.h"
#include <QClipboard>
#include <QFormLayout>
#include <QGroupBox>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QListWidget>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

ScreenToolsWidget::ScreenToolsWidget(ScreenToolManager *manager, const ModuleInfo &info, QWidget *parent)
    : QWidget(parent)
    , m_manager(manager)
{
    setupUi(info);
    connect(m_manager, &ScreenToolManager::colorPicked, this, &ScreenToolsWidget::onColorPicked);
    connect(m_manager, &ScreenToolManager::ocrCompleted, this, &ScreenToolsWidget::onOcrCompleted);
    connect(m_manager, &ScreenToolManager::ocrFailed, this, &ScreenToolsWidget::onOcrFailed);
}

void ScreenToolsWidget::setupUi(const ModuleInfo &info)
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

    QHBoxLayout *actionRow = new QHBoxLayout();
    QPushButton *pickColorBtn = new QPushButton(QStringLiteral("🎨 Pick Screen Color"), this);
    QPushButton *ocrBtn = new QPushButton(QStringLiteral("🔍 Quick OCR Region"), this);
    actionRow->addWidget(pickColorBtn);
    actionRow->addWidget(ocrBtn);
    actionRow->addStretch();
    root->addLayout(actionRow);

    QFormLayout *shortcutForm = new QFormLayout();
    m_colorShortcutEdit = new QKeySequenceEdit(QKeySequence::fromString(m_manager->getColorPickerShortcut()), this);
    m_ocrShortcutEdit = new QKeySequenceEdit(QKeySequence::fromString(m_manager->getOcrShortcut()), this);
    shortcutForm->addRow(QStringLiteral("Color Picker Hotkey:"), m_colorShortcutEdit);
    shortcutForm->addRow(QStringLiteral("Quick OCR Hotkey:"), m_ocrShortcutEdit);
    root->addLayout(shortcutForm);

    QGroupBox *colorsBox = new QGroupBox(QStringLiteral("Picked Colors (Double-click to copy HEX)"), this);
    QVBoxLayout *colorsLayout = new QVBoxLayout(colorsBox);
    m_colorsList = new QListWidget(colorsBox);
    m_colorsList->setMaximumHeight(130);
    colorsLayout->addWidget(m_colorsList);
    root->addWidget(colorsBox);

    QGroupBox *ocrBox = new QGroupBox(QStringLiteral("Last OCR Output (Auto-copied to clipboard)"), this);
    QVBoxLayout *ocrLayout = new QVBoxLayout(ocrBox);
    m_ocrOutputEdit = new QPlainTextEdit(ocrBox);
    m_ocrOutputEdit->setPlaceholderText(QStringLiteral("Select a screen region to extract text with Windows OCR..."));
    ocrLayout->addWidget(m_ocrOutputEdit);

    QPushButton *copyOcrBtn = new QPushButton(QStringLiteral("Copy OCR Text"), ocrBox);
    ocrLayout->addWidget(copyOcrBtn);
    root->addWidget(ocrBox, 1);

    connect(pickColorBtn, &QPushButton::clicked, m_manager, &ScreenToolManager::startColorPicker);
    connect(ocrBtn, &QPushButton::clicked, m_manager, &ScreenToolManager::startQuickOcr);
    connect(m_colorShortcutEdit, &QKeySequenceEdit::keySequenceChanged, this, [this](const QKeySequence &seq) {
        m_manager->setColorPickerShortcut(seq.toString(QKeySequence::NativeText));
    });
    connect(m_ocrShortcutEdit, &QKeySequenceEdit::keySequenceChanged, this, [this](const QKeySequence &seq) {
        m_manager->setOcrShortcut(seq.toString(QKeySequence::NativeText));
    });
    connect(m_colorsList, &QListWidget::itemDoubleClicked, this, [](QListWidgetItem *item) {
        if (!item) return;
        const QString hex = item->data(Qt::UserRole).toString();
        if (QClipboard *cb = QGuiApplication::clipboard()) {
            cb->setText(hex);
        }
    });
    connect(copyOcrBtn, &QPushButton::clicked, this, [this]() {
        if (QClipboard *cb = QGuiApplication::clipboard()) {
            cb->setText(m_ocrOutputEdit->toPlainText());
        }
    });
}

void ScreenToolsWidget::onColorPicked(const QColor &color, const QString &hexString)
{
    QPixmap swatch(16, 16);
    swatch.fill(color);
    const QString label = QStringLiteral("%1   |   RGB(%2, %3, %4)   |   HSL(%5, %6%, %7%)")
                              .arg(hexString)
                              .arg(color.red())
                              .arg(color.green())
                              .arg(color.blue())
                              .arg(qMax(0, color.hslHue()))
                              .arg(qRound(color.hslSaturationF() * 100))
                              .arg(qRound(color.lightnessF() * 100));
    QListWidgetItem *item = new QListWidgetItem(QIcon(swatch), label);
    item->setData(Qt::UserRole, hexString);
    m_colorsList->insertItem(0, item);
}

void ScreenToolsWidget::onOcrCompleted(const QString &text)
{
    m_ocrOutputEdit->setPlainText(text.isEmpty() ? QStringLiteral("(No text detected)") : text);
}

void ScreenToolsWidget::onOcrFailed(const QString &errorMsg)
{
    m_ocrOutputEdit->setPlainText(QStringLiteral("OCR Error: %1").arg(errorMsg));
}
