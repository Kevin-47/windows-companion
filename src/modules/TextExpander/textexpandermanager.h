#ifndef TEXTEXPANDERMANAGER_H
#define TEXTEXPANDERMANAGER_H

#include <QObject>
#include <QString>
#include <QList>

struct TextSnippet {
    QString id;
    QString trigger;
    QString replacement;
    bool enabled = true;
};

class TextExpanderManager : public QObject
{
    Q_OBJECT
public:
    explicit TextExpanderManager(QObject *parent = nullptr);
    ~TextExpanderManager() override;

    bool isEnabled() const { return m_enabled; }
    void setEnabled(bool enabled);

    QList<TextSnippet> getSnippets() const { return m_snippets; }
    void addOrUpdateSnippet(const TextSnippet &snippet);
    void removeSnippet(const QString &id);

signals:
    void snippetsChanged();
    void enabledChanged(bool enabled);
    void snippetExpanded(const QString &trigger);

private:
    void loadSnippets();
    void saveSnippets() const;
    QString snippetsFilePath() const;
    void installHook();
    void uninstallHook();
    void handleKeyEvent(quint32 vkCode, quint32 scanCode);
    void performExpansion(const QString &trigger, const QString &replacement);

    bool m_enabled = true;
    bool m_isExpanding = false;
    QList<TextSnippet> m_snippets;
    QString m_buffer;
    quintptr m_lastForegroundHwnd = 0;

#ifdef Q_OS_WIN
    void *m_keyboardHook = nullptr;
    static TextExpanderManager *s_instance;
    static long long __stdcall lowLevelKeyboardProc(int nCode, unsigned long long wParam, long long lParam);
#endif
};

#endif // TEXTEXPANDERMANAGER_H
