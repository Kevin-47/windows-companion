#ifndef TEXTEXPANDERWIDGET_H
#define TEXTEXPANDERWIDGET_H

#include <QWidget>
#include "../moduleinfo.h"
#include "textexpandermanager.h"

class QCheckBox;
class QListWidget;
class QListWidgetItem;

class TextExpanderWidget : public QWidget
{
    Q_OBJECT
public:
    explicit TextExpanderWidget(TextExpanderManager *manager, const ModuleInfo &info, QWidget *parent = nullptr);

private slots:
    void refreshList();
    void onAddSnippet();
    void onEditSnippet();
    void onRemoveSnippet();

private:
    void setupUi(const ModuleInfo &info);

    TextExpanderManager *m_manager = nullptr;
    QCheckBox *m_enableCheck = nullptr;
    QListWidget *m_listWidget = nullptr;
};

#endif // TEXTEXPANDERWIDGET_H
