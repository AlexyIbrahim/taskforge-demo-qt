#ifndef SHELLPROCESS_H
#define SHELLPROCESS_H

#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QString>
#include <QStringList>
#include "src/core/utils/logger.h"

class ShellProcess : public QObject
{
    Q_OBJECT
public:
    explicit ShellProcess(QObject *parent = nullptr);
    ~ShellProcess();

    
    void startScript(const QString& scriptPath, const QStringList& params = QStringList());
    void stopScript(bool graceful = true);
    bool isRunning() const;
    
    
    QString runShellScript(const QString& scriptPath, const QStringList& params = QStringList());

    int exitCode() const;
    QString errorOutput() const;

signals:
    void outputReceived(const QString& output);
    void errorReceived(const QString& error);
    void scriptFinished(int exitCode, bool success);
    void scriptStarted();

private slots:
    void onProcessStarted();
    void onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onProcessErrorOccurred(QProcess::ProcessError error);
    void onReadyReadStandardOutput();
    void onReadyReadStandardError();
    void onKillTimeout();

private:
    QProcess* m_process;
    QTimer* m_killTimer;
    QString m_scriptPath;
    bool m_isRunning;
    
    void setupProcessConnections();
    void cleanupProcess();
};

#endif 
