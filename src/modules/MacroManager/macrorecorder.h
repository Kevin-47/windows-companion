#ifndef MACRORECORDER_H
#define MACRORECORDER_H

#include <QObject>
#include <QList>
#include <QSharedPointer>
#include <QElapsedTimer>
#include <QTimer>
#include "Actions/action.h"

class MacroRecorder : public QObject
{
    Q_OBJECT
public:
    explicit MacroRecorder(QObject *parent = nullptr);
    ~MacroRecorder();

    bool isRecording() const { return m_recording; }
    void startRecording();
    QList<QSharedPointer<Action>> stopRecording();

    QList<QSharedPointer<Action>> recordedActions() const { return m_actions; }

signals:
    void recordingStarted();
    void recordingStopped(int actionCount);
    void actionRecorded(QSharedPointer<Action> action);

private slots:
    void checkForegroundApp();

private:
    void flushTextBuffer();
    void recordDelayIfNeeded();
    void handleKeyEvent(quint32 vkCode, quint32 scanCode);
    QString foregroundProcessPath() const;

    bool m_recording = false;
    QList<QSharedPointer<Action>> m_actions;
    QString m_textBuffer;
    QString m_lastAppPath;
    QElapsedTimer m_elapsedTimer;
    QTimer *m_appPollTimer = nullptr;

#ifdef Q_OS_WIN
    void *m_keyboardHook = nullptr;
    static MacroRecorder *s_instance;
    static long long __stdcall lowLevelKeyboardProc(int nCode, unsigned long long wParam, long long lParam);
#endif
};

#endif // MACRORECORDER_H
