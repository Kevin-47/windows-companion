#ifndef WINDOWTOOLSWIDGET_H
#define WINDOWTOOLSWIDGET_H

#include <QWidget>
#include "../moduleinfo.h"
#include "windowmanager.h"

class QListWidget;
class QListWidgetItem;
class QSlider;
class QLabel;
class QKeySequenceEdit;

class WindowToolsWidget : public QWidget
{
    Q_OBJECT
public:
    explicit WindowToolsWidget(WindowManager *manager, const ModuleInfo &info, QWidget *parent = nullptr);

private slots:
    void refreshZones();
    void refreshWindows();
    void onAddZoneClicked();
    void onEditZoneClicked();
    void onRemoveZoneClicked();
    void onSnapSelectedWindow();
    void onTogglePinSelected();
    void onOpacitySliderChanged(int value);
    void onResetOpacityClicked();
    void onSelectedWindowChanged(QListWidgetItem *current, QListWidgetItem *previous);

private:
    void setupUi(const ModuleInfo &info);

    WindowManager *m_manager = nullptr;
    QListWidget *m_zonesList = nullptr;
    QListWidget *m_windowsList = nullptr;
    QSlider *m_opacitySlider = nullptr;
    QLabel *m_opacityValueLabel = nullptr;
    QKeySequenceEdit *m_pinShortcutEdit = nullptr;
    QKeySequenceEdit *m_opDownShortcutEdit = nullptr;
    QKeySequenceEdit *m_opUpShortcutEdit = nullptr;
};

#endif // WINDOWTOOLSWIDGET_H
