#include "windowtoolswidget.h"
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QSplitter>
#include <QVBoxLayout>

namespace {
bool showZoneEditorDialog(QWidget *parent, SnapZone &zone, bool isNew)
{
    QDialog dlg(parent);
    dlg.setWindowTitle(isNew ? QStringLiteral("Add Custom Snap Zone") : QStringLiteral("Edit Snap Zone"));
    QFormLayout *form = new QFormLayout(&dlg);

    QLineEdit *nameEdit = new QLineEdit(zone.name, &dlg);
    QSpinBox *xSpin = new QSpinBox(&dlg);
    xSpin->setRange(0, 95);
    xSpin->setSuffix(QStringLiteral("%"));
    xSpin->setValue(qRound(zone.xPct * 100));

    QSpinBox *ySpin = new QSpinBox(&dlg);
    ySpin->setRange(0, 95);
    ySpin->setSuffix(QStringLiteral("%"));
    ySpin->setValue(qRound(zone.yPct * 100));

    QSpinBox *wSpin = new QSpinBox(&dlg);
    wSpin->setRange(5, 100);
    wSpin->setSuffix(QStringLiteral("%"));
    wSpin->setValue(qRound(zone.wPct * 100));

    QSpinBox *hSpin = new QSpinBox(&dlg);
    hSpin->setRange(5, 100);
    hSpin->setSuffix(QStringLiteral("%"));
    hSpin->setValue(qRound(zone.hPct * 100));

    QKeySequenceEdit *shortcutEdit = new QKeySequenceEdit(QKeySequence::fromString(zone.shortcut), &dlg);

    form->addRow(QStringLiteral("Zone Name:"), nameEdit);
    form->addRow(QStringLiteral("Left (X%):"), xSpin);
    form->addRow(QStringLiteral("Top (Y%):"), ySpin);
    form->addRow(QStringLiteral("Width (W%):"), wSpin);
    form->addRow(QStringLiteral("Height (H%):"), hSpin);
    form->addRow(QStringLiteral("Global Hotkey:"), shortcutEdit);

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    form->addRow(buttons);

    if (dlg.exec() != QDialog::Accepted || nameEdit->text().trimmed().isEmpty()) {
        return false;
    }

    zone.name = nameEdit->text().trimmed();
    zone.xPct = xSpin->value() / 100.0;
    zone.yPct = ySpin->value() / 100.0;
    zone.wPct = wSpin->value() / 100.0;
    zone.hPct = hSpin->value() / 100.0;
    zone.shortcut = shortcutEdit->keySequence().toString(QKeySequence::NativeText);
    return true;
}
}

WindowToolsWidget::WindowToolsWidget(WindowManager *manager, const ModuleInfo &info, QWidget *parent)
    : QWidget(parent)
    , m_manager(manager)
{
    setupUi(info);
    refreshZones();
    refreshWindows();

    connect(m_manager, &WindowManager::zonesChanged, this, &WindowToolsWidget::refreshZones);
}

void WindowToolsWidget::setupUi(const ModuleInfo &info)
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

    QSplitter *splitter = new QSplitter(Qt::Horizontal, this);
    root->addWidget(splitter, 1);

    // Left: Snap Zones
    QGroupBox *zonesBox = new QGroupBox(QStringLiteral("Snap Zones & Custom Layouts"), splitter);
    QVBoxLayout *zonesLayout = new QVBoxLayout(zonesBox);

    m_zonesList = new QListWidget(zonesBox);
    zonesLayout->addWidget(m_zonesList);

    QHBoxLayout *zoneBtnRow = new QHBoxLayout();
    QPushButton *addZoneBtn = new QPushButton(QStringLiteral("Add Zone"), zonesBox);
    QPushButton *editZoneBtn = new QPushButton(QStringLiteral("Edit"), zonesBox);
    QPushButton *removeZoneBtn = new QPushButton(QStringLiteral("Remove"), zonesBox);
    QPushButton *snapBtn = new QPushButton(QStringLiteral("Snap Selected Window"), zonesBox);
    zoneBtnRow->addWidget(addZoneBtn);
    zoneBtnRow->addWidget(editZoneBtn);
    zoneBtnRow->addWidget(removeZoneBtn);
    zonesLayout->addLayout(zoneBtnRow);
    zonesLayout->addWidget(snapBtn);

    // Right: Open Windows + Always-on-Top + Opacity
    QGroupBox *winBox = new QGroupBox(QStringLiteral("Always-on-Top & Opacity Pin"), splitter);
    QVBoxLayout *winLayout = new QVBoxLayout(winBox);

    QHBoxLayout *winHeader = new QHBoxLayout();
    winHeader->addWidget(new QLabel(QStringLiteral("Open Windows:"), winBox));
    winHeader->addStretch();
    QPushButton *refreshWinBtn = new QPushButton(QStringLiteral("Refresh"), winBox);
    winHeader->addWidget(refreshWinBtn);
    winLayout->addLayout(winHeader);

    m_windowsList = new QListWidget(winBox);
    winLayout->addWidget(m_windowsList);

    QHBoxLayout *pinRow = new QHBoxLayout();
    QPushButton *togglePinBtn = new QPushButton(QStringLiteral("Toggle Always-on-Top"), winBox);
    QPushButton *resetOpacityBtn = new QPushButton(QStringLiteral("Reset 100%"), winBox);
    pinRow->addWidget(togglePinBtn);
    pinRow->addWidget(resetOpacityBtn);
    winLayout->addLayout(pinRow);

    QHBoxLayout *opRow = new QHBoxLayout();
    opRow->addWidget(new QLabel(QStringLiteral("Opacity:"), winBox));
    m_opacitySlider = new QSlider(Qt::Horizontal, winBox);
    m_opacitySlider->setRange(20, 100);
    m_opacitySlider->setValue(100);
    m_opacityValueLabel = new QLabel(QStringLiteral("100%"), winBox);
    opRow->addWidget(m_opacitySlider, 1);
    opRow->addWidget(m_opacityValueLabel);
    winLayout->addLayout(opRow);

    QFormLayout *hotkeyForm = new QFormLayout();
    m_pinShortcutEdit = new QKeySequenceEdit(QKeySequence::fromString(m_manager->getAlwaysOnTopShortcut()), winBox);
    m_opDownShortcutEdit = new QKeySequenceEdit(QKeySequence::fromString(m_manager->getOpacityDownShortcut()), winBox);
    m_opUpShortcutEdit = new QKeySequenceEdit(QKeySequence::fromString(m_manager->getOpacityUpShortcut()), winBox);
    hotkeyForm->addRow(QStringLiteral("Pin Active Window:"), m_pinShortcutEdit);
    hotkeyForm->addRow(QStringLiteral("Opacity -10%:"), m_opDownShortcutEdit);
    hotkeyForm->addRow(QStringLiteral("Opacity +10%:"), m_opUpShortcutEdit);
    winLayout->addLayout(hotkeyForm);

    connect(addZoneBtn, &QPushButton::clicked, this, &WindowToolsWidget::onAddZoneClicked);
    connect(editZoneBtn, &QPushButton::clicked, this, &WindowToolsWidget::onEditZoneClicked);
    connect(removeZoneBtn, &QPushButton::clicked, this, &WindowToolsWidget::onRemoveZoneClicked);
    connect(snapBtn, &QPushButton::clicked, this, &WindowToolsWidget::onSnapSelectedWindow);
    connect(m_zonesList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *) { onEditZoneClicked(); });

    connect(refreshWinBtn, &QPushButton::clicked, this, &WindowToolsWidget::refreshWindows);
    connect(togglePinBtn, &QPushButton::clicked, this, &WindowToolsWidget::onTogglePinSelected);
    connect(resetOpacityBtn, &QPushButton::clicked, this, &WindowToolsWidget::onResetOpacityClicked);
    connect(m_opacitySlider, &QSlider::valueChanged, this, &WindowToolsWidget::onOpacitySliderChanged);
    connect(m_windowsList, &QListWidget::currentItemChanged, this, &WindowToolsWidget::onSelectedWindowChanged);

    connect(m_pinShortcutEdit, &QKeySequenceEdit::keySequenceChanged, this, [this](const QKeySequence &seq) {
        m_manager->setAlwaysOnTopShortcut(seq.toString(QKeySequence::NativeText));
    });
    connect(m_opDownShortcutEdit, &QKeySequenceEdit::keySequenceChanged, this, [this](const QKeySequence &seq) {
        m_manager->setOpacityDownShortcut(seq.toString(QKeySequence::NativeText));
    });
    connect(m_opUpShortcutEdit, &QKeySequenceEdit::keySequenceChanged, this, [this](const QKeySequence &seq) {
        m_manager->setOpacityUpShortcut(seq.toString(QKeySequence::NativeText));
    });
}

void WindowToolsWidget::refreshZones()
{
    m_zonesList->clear();
    for (const SnapZone &z : m_manager->getSnapZones()) {
        const QString shortcutStr = z.shortcut.isEmpty() ? QStringLiteral("No hotkey") : z.shortcut;
        const QString label = QStringLiteral("%1  (%2%, %3%, %4%×%5%)  [%6]")
                                  .arg(z.name)
                                  .arg(qRound(z.xPct * 100))
                                  .arg(qRound(z.yPct * 100))
                                  .arg(qRound(z.wPct * 100))
                                  .arg(qRound(z.hPct * 100))
                                  .arg(shortcutStr);
        QListWidgetItem *item = new QListWidgetItem(label, m_zonesList);
        item->setData(Qt::UserRole, z.id);
    }
}

void WindowToolsWidget::refreshWindows()
{
    m_windowsList->clear();
    for (const OpenWindowInfo &w : m_manager->listOpenWindows()) {
        const QString pinBadge = w.alwaysOnTop ? QStringLiteral("[PINNED] ") : QString();
        const QString label = QStringLiteral("%1%2 (%3) — %4%")
                                  .arg(pinBadge, w.title, w.processName)
                                  .arg(w.opacityPercent);
        QListWidgetItem *item = new QListWidgetItem(label, m_windowsList);
        item->setData(Qt::UserRole, QVariant::fromValue<quintptr>(w.hwnd));
        item->setData(Qt::UserRole + 1, w.opacityPercent);
    }
}

void WindowToolsWidget::onAddZoneClicked()
{
    SnapZone z;
    z.name = QStringLiteral("Custom Zone");
    if (showZoneEditorDialog(this, z, true)) {
        m_manager->addOrUpdateZone(z);
    }
}

void WindowToolsWidget::onEditZoneClicked()
{
    QListWidgetItem *item = m_zonesList->currentItem();
    if (!item) return;
    const QString zoneId = item->data(Qt::UserRole).toString();
    for (SnapZone z : m_manager->getSnapZones()) {
        if (z.id == zoneId) {
            if (showZoneEditorDialog(this, z, false)) {
                m_manager->addOrUpdateZone(z);
            }
            break;
        }
    }
}

void WindowToolsWidget::onRemoveZoneClicked()
{
    QListWidgetItem *item = m_zonesList->currentItem();
    if (!item) return;
    m_manager->removeZone(item->data(Qt::UserRole).toString());
}

void WindowToolsWidget::onSnapSelectedWindow()
{
    QListWidgetItem *zoneItem = m_zonesList->currentItem();
    QListWidgetItem *winItem = m_windowsList->currentItem();
    if (!zoneItem || !winItem) return;

    const QString zoneId = zoneItem->data(Qt::UserRole).toString();
    const quintptr hwnd = winItem->data(Qt::UserRole).value<quintptr>();
    m_manager->snapWindow(hwnd, zoneId);
}

void WindowToolsWidget::onTogglePinSelected()
{
    QListWidgetItem *winItem = m_windowsList->currentItem();
    if (!winItem) return;
    const quintptr hwnd = winItem->data(Qt::UserRole).value<quintptr>();
    m_manager->toggleAlwaysOnTop(hwnd);
    refreshWindows();
}

void WindowToolsWidget::onOpacitySliderChanged(int value)
{
    m_opacityValueLabel->setText(QStringLiteral("%1%").arg(value));
    QListWidgetItem *winItem = m_windowsList->currentItem();
    if (!winItem) return;
    const quintptr hwnd = winItem->data(Qt::UserRole).value<quintptr>();
    m_manager->setWindowOpacity(hwnd, value);
}

void WindowToolsWidget::onResetOpacityClicked()
{
    m_opacitySlider->setValue(100);
    refreshWindows();
}

void WindowToolsWidget::onSelectedWindowChanged(QListWidgetItem *current, QListWidgetItem *previous)
{
    Q_UNUSED(previous);
    if (!current) return;
    const int opacity = current->data(Qt::UserRole + 1).toInt();
    m_opacitySlider->blockSignals(true);
    m_opacitySlider->setValue(qBound(20, opacity, 100));
    m_opacityValueLabel->setText(QStringLiteral("%1%").arg(qBound(20, opacity, 100)));
    m_opacitySlider->blockSignals(false);
}
