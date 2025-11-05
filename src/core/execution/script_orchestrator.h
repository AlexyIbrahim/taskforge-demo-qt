#ifndef SCRIPTORCHESTRATOR_H
#define SCRIPTORCHESTRATOR_H

#include <QObject>
#include <QString>
#include <QMap>
#include <QStringList>
#include <QDateTime>
#include <QVariantMap>
#include <QQueue>

class ScriptModel;
class ProcessExecutor;

struct ExecutionContext {
    ProcessExecutor* executor = nullptr;
    QStringList logs;  
    QString executedCommand;
    QString scriptPath;
    QString scriptAlias;
    QDateTime startTime;
    bool isRunning = false;
};

struct QueuedExecution {
    ScriptModel* scriptModel = nullptr;
    QVariantMap parameters;
    QDateTime queuedTime;
};

class ScriptOrchestrator : public QObject {
    Q_OBJECT
    
public:
    explicit ScriptOrchestrator(QObject *parent = nullptr);
    ~ScriptOrchestrator();
    
    
    Q_INVOKABLE void startScript(ScriptModel* scriptModel, bool skipAutoOpen = false);
    Q_INVOKABLE void startScriptWithParameters(ScriptModel* scriptModel, const QVariantMap& parameters, bool skipAutoOpen = false);
    Q_INVOKABLE void stopScript(const QString& scriptPath);
    Q_INVOKABLE void stopAllScripts();
    Q_INVOKABLE bool isScriptRunning(const QString& scriptPath);
    
    
    Q_INVOKABLE void queueScript(ScriptModel* scriptModel, const QVariantMap& parameters = QVariantMap());
    Q_INVOKABLE int getQueueLength(const QString& scriptPath) const;
    Q_INVOKABLE void clearQueue(const QString& scriptPath);
    
    
    Q_INVOKABLE QStringList getLogs(const QString& scriptPath) const;
    Q_INVOKABLE void clearLogs(const QString& scriptPath);
    
    
    Q_INVOKABLE QString getExecutedCommand(const QString& scriptPath) const;
    Q_INVOKABLE QDateTime getStartTime(const QString& scriptPath) const;
    
signals:
    void scriptStarted(const QString& scriptPath);
    void scriptFinished(const QString& scriptPath, bool success);
    void scriptOutput(const QString& scriptPath, const QString& output);
    void scriptError(const QString& scriptPath, const QString& error);
    void scriptPtyMasterFd(const QString& scriptPath, int masterFd);
    void scriptRunningStateChanged(const QString& scriptPath, bool isRunning);
    void openOutputWindow(const QString& scriptPath, const QString& scriptAlias, const QString& executedCommand, bool shouldShow);
    void scriptQueued(const QString& scriptPath, int queuePosition);
    
private slots:
    void onExecutorStarted();
    void onExecutorOutput(const QString& output);
    void onExecutorError(const QString& error);
    void onExecutorFinished(bool success);
    
private:
    QMap<QString, ExecutionContext*> m_runningExecutions;
    QMap<QString, QQueue<QueuedExecution>> m_scriptQueues;
    static const int MAX_QUEUE_SIZE = 10;
    
    QString getScriptKey(const QString& scriptPath) const;
    ProcessExecutor* createExecutorForScript(ScriptModel* script);
    void appendLog(const QString& scriptPath, const QString& text);
    bool ensureInternalScriptFile(ScriptModel* script);
    void updateLastRunTime(const QString& scriptPath);
    void processQueue(const QString& scriptPath);
};

#endif 

