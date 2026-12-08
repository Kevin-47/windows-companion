#ifndef SETTINGSWIDGET_H
#define SETTINGSWIDGET_H

#include <QWidget>

class QComboBox;

namespace Ui {
class SettingsWidget;
}

class SettingsWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SettingsWidget(QWidget *parent = nullptr);
    ~SettingsWidget();

signals:
    void quickLauncherShortcutChanged(const QString &shortcut);

private slots:
    // Slot for when the combo box selection changes
    void onStyleComboBoxCurrentIndexChanged(int index);
    void onStartupCheckBoxToggled(bool checked);
    void onSaveApiKeyClicked();
    void onQuickLauncherShortcutChanged(int index);

private:
    void loadSettings();
    void saveSettings(const QString &styleName);
    void setStartupRegistry(bool enabled);
    void setupQuickLauncherSettings();

    Ui::SettingsWidget *ui;
    QComboBox *m_quickLauncherCombo = nullptr;
};

#endif // SETTINGSWIDGET_H
