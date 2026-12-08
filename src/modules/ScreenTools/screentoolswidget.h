#ifndef SCREENTOOLSWIDGET_H
#define SCREENTOOLSWIDGET_H

#include <QWidget>
#include "../moduleinfo.h"
#include "screentoolmanager.h"

class QListWidget;
class QPlainTextEdit;
class QKeySequenceEdit;

class ScreenToolsWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ScreenToolsWidget(ScreenToolManager *manager, const ModuleInfo &info, QWidget *parent = nullptr);

private slots:
    void onColorPicked(const QColor &color, const QString &hexString);
    void onOcrCompleted(const QString &text);
    void onOcrFailed(const QString &errorMsg);

private:
    void setupUi(const ModuleInfo &info);

    ScreenToolManager *m_manager = nullptr;
    QListWidget *m_colorsList = nullptr;
    QPlainTextEdit *m_ocrOutputEdit = nullptr;
    QKeySequenceEdit *m_colorShortcutEdit = nullptr;
    QKeySequenceEdit *m_ocrShortcutEdit = nullptr;
};

#endif // SCREENTOOLSWIDGET_H
