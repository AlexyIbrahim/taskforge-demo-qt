#ifndef PROCESSEXECUTOR_H
#define PROCESSEXECUTOR_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QProcess>
#include <QVariantMap>
#include <QTimer>
#include <QSocketNotifier>

class ScriptModel;
class ScriptParameter;

class ProcessExecutor : public QObject
{
    Q_OBJECT

public:
    explicit ProcessExecutor(QObject *parent = nullptr);
    virtual ~ProcessExecutor();

    
    virtual void start(const ScriptModel* script);
    virtual void stop(bool graceful = true);
    virtual bool isRunning() const { return m_isRunning; }
    
    
    virtual void prepareCommand(const ScriptModel* script);
    
    
    virtual QString detectInterpreter(const ScriptModel* script) = 0;
    virtual QStringList buildCommand(const ScriptModel* script) = 0;
    
    
    virtual void setUsePty(bool use) { m_usePty = use; }
    virtual bool usesPty() const { return m_usePty; }
    virtual QProcess* getProcess() { return m_process; }
    virtual int getPtyMasterFd() const;

    
    
    virtual QString getExecutablePath() const { return m_executablePath; }
    virtual QStringList getArguments() const { return m_arguments; }
    virtual QString getFullCommandString() const;
    virtual QString getWorkingDirectory() const { return QString(); }
    virtual void setWorkingDirectory(const QString& dir) { Q_UNUSED(dir) }
    
    
    virtual bool validateScript(const ScriptModel* script) const;
    virtual QString getScriptPath(const ScriptModel* script) const;
    virtual QStringList parseParameters(const QString& parameters) const;
    
    
    virtual void setRuntimeParameters(const QVariantMap& parameters) { m_runtimeParameters = parameters; }
    virtual QVariantMap getRuntimeParameters() const { return m_runtimeParameters; }
    virtual QStringList formatParameters(const QVariantList& paramDefs, 
                                        const QVariantMap& paramValues, 
                                        const QString& style) const;
    virtual QString injectParametersIntoCommand(const QString& command, 
                                                const QVariantMap& paramValues) const;

signals:
    void started();
    void outputReceived(const QString& output);
    void errorReceived(const QString& error);
    void finished(int exitCode, bool success);
    void validationFailed(const QString& error);

protected slots:
    
    void onProcessStarted();
    void onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onProcessErrorOccurred(QProcess::ProcessError error);
    void onReadyReadStandardOutput();
    void onReadyReadStandardError();
    void onKillTimeout();

protected:
    
    QStringList parseCommandLine(const QString& command) const;
    bool isExecutable(const QString& path) const;
    QString findExecutable(const QString& name) const;
    void setupProcessConnections();
    void cleanupProcess();
    
    
    bool setupPty();
    void closePty();
    void onPtyReadyRead();
    
#ifdef Q_OS_WIN
    
    bool isConPtyAvailable();
    bool setupConPty();
    void closeConPty();
    void onConPtyReadyRead();
#endif
    
    
    bool m_isRunning;
    bool m_usePty;
    QString m_scriptPath;
    QString m_executablePath;
    QStringList m_arguments;
    QVariantMap m_runtimeParameters;
    
    
    QProcess* m_process;
    QTimer* m_killTimer;
    int m_killTimeout;
    
    
    int m_masterFd;
    int m_slaveFd;
    QSocketNotifier* m_readNotifier;
    
#ifdef Q_OS_WIN
    
    void* m_hPseudoConsoleIn;
    void* m_hPseudoConsoleOut;
    void* m_hpc;
    void* m_hPipeIn;
    void* m_hPipeOut;
    QSocketNotifier* m_winReadNotifier;
#endif
};

#endif 
