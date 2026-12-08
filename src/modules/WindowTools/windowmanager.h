#ifndef WINDOWMANAGER_H
#define WINDOWMANAGER_H

#include <QObject>
#include <QString>
#include <QList>
#include <QMap>
#include <qhotkey.h>

struct SnapZone {
    QString id;
    QString name;
    double xPct = 0.0;      // 0.0 - 1.0
    double yPct = 0.0;      // 0.0 - 1.0
    double wPct = 0.5;      // 0.0 - 1.0
    double hPct = 1.0;      // 0.0 - 1.0
    QString shortcut;       // e.g. "Ctrl+Alt+Left"
};

struct OpenWindowInfo {
    quintptr hwnd = 0;
    QString title;
    QString processName;
    bool alwaysOnTop = false;
    int opacityPercent = 100;
};

class WindowManager : public QObject
{
    Q_OBJECT
public:
    explicit WindowManager(QObject *parent = nullptr);
    ~WindowManager() override;

    QList<SnapZone> getSnapZones() const { return m_zones; }
    void addOrUpdateZone(const SnapZone &zone);
    void removeZone(const QString &zoneId);

    QString getAlwaysOnTopShortcut() const { return m_pinShortcut; }
    void setAlwaysOnTopShortcut(const QString &shortcut);

    QString getOpacityDownShortcut() const { return m_opacityDownShortcut; }
    void setOpacityDownShortcut(const QString &shortcut);

    QString getOpacityUpShortcut() const { return m_opacityUpShortcut; }
    void setOpacityUpShortcut(const QString &shortcut);

    QList<OpenWindowInfo> listOpenWindows() const;

public slots:
    bool snapForegroundWindow(const QString &zoneId);
    bool snapWindow(quintptr hwndValue, const QString &zoneId);

    bool toggleAlwaysOnTopForeground();
    bool toggleAlwaysOnTop(quintptr hwndValue);

    bool setWindowOpacity(quintptr hwndValue, int opacityPercent);
    bool adjustForegroundOpacity(int deltaPercent);

signals:
    void zonesChanged();
    void statusMessage(const QString &title, const QString &message);

private:
    void loadConfig();
    void saveConfig() const;
    void registerHotkeys();
    void clearHotkeys();
    QString configFilePath() const;
    void loadDefaultZones();

    QList<SnapZone> m_zones;
    QList<QHotkey *> m_zoneHotkeys;

    QString m_pinShortcut = QStringLiteral("Ctrl+Alt+T");
    QString m_opacityDownShortcut = QStringLiteral("Ctrl+Alt+[");
    QString m_opacityUpShortcut = QStringLiteral("Ctrl+Alt+]");
    QHotkey *m_pinHotkey = nullptr;
    QHotkey *m_opacityDownHotkey = nullptr;
    QHotkey *m_opacityUpHotkey = nullptr;
};

#endif // WINDOWMANAGER_H
