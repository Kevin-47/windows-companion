#ifndef SCREENTOOLMANAGER_H
#define SCREENTOOLMANAGER_H

#include <QObject>
#include <QColor>
#include <QImage>
#include <QString>
#include <qhotkey.h>

class ScreenCaptureOverlay;

class ScreenToolManager : public QObject
{
    Q_OBJECT
public:
    explicit ScreenToolManager(QObject *parent = nullptr);
    ~ScreenToolManager() override;

    QString getColorPickerShortcut() const { return m_colorShortcut; }
    void setColorPickerShortcut(const QString &shortcut);

    QString getOcrShortcut() const { return m_ocrShortcut; }
    void setOcrShortcut(const QString &shortcut);

public slots:
    void startColorPicker();
    void startQuickOcr();

signals:
    void colorPicked(const QColor &color, const QString &hexString);
    void ocrCompleted(const QString &text);
    void ocrFailed(const QString &errorMsg);
    void statusMessage(const QString &title, const QString &message);

private:
    void registerHotkeys();
    void runWindowsOcr(const QImage &image);

    QString m_colorShortcut = QStringLiteral("Ctrl+Shift+C");
    QString m_ocrShortcut = QStringLiteral("Ctrl+Shift+O");
    QHotkey *m_colorHotkey = nullptr;
    QHotkey *m_ocrHotkey = nullptr;
    ScreenCaptureOverlay *m_activeOverlay = nullptr;
};

#endif // SCREENTOOLMANAGER_H
