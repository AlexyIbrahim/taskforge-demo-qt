#include "shell_process.h"
#include "src/helpers/process/base/process_manager.h"
#include <QDebug>

ShellProcess::ShellProcess(QObject *parent)
    : QObject{parent}
    , m_process(nullptr)
    , m_killTimer(nullptr)
    , m_isRunning(false)
{
    m_process = new QProcess(this);
    m_killTimer = new QTimer(this);
    m_killTimer->setSingleShot(true);
    m_killTimer->setInterval(3000); 
    
    setupProcessConnections();
}

ShellProcess::~ShellProcess()
{
    if (m_isRunning) {
        stopScript(false); 
    }
}

void ShellProcess::startScript(const QString& scriptPath, const QStringList& params)
{
    if (m_isRunning) {
        qWarning() << "Script is already running, stopping previous script first";
        stopScript(false);
    }
    
    m_scriptPath = scriptPath;
    m_isRunning = true;
    
    
    auto [isInstalled, programPath] = ProcessManager::commandReachable("bash");
    if (!isInstalled) {
        emit errorReceived("Bash not found in PATH");
        emit scriptFinished(-1, false);
        m_isRunning = false;
        return;
    }
    
    
    QStringList arguments;
    arguments << scriptPath;
    arguments << params;
    
    qLog("ShellProcess") << "Starting script:" << programPath.value() << arguments;
    
    
    m_process->start(programPath.value(), arguments);
}

void ShellProcess::stopScript(bool graceful)
{
    if (!m_isRunning || !m_process) {
        return;
    }
    
    if (graceful) {
        qLog("ShellProcess") << "Stopping script gracefully (SIGTERM)";
        m_process->terminate();
        
        
        connect(m_killTimer, &QTimer::timeout, this, &ShellProcess::onKillTimeout);
        m_killTimer->start();
    } else {
        qLog("ShellProcess") << "Force killing script (SIGKILL)";
        m_process->kill();
        m_isRunning = false;
    }
}

bool ShellProcess::isRunning() const
{
    return m_isRunning;
}

QString ShellProcess::runShellScript(const QString& scriptPath, const QStringList& params)
{
    
    startScript(scriptPath, params);
    
    
    if (m_process) {
        m_process->waitForFinished(-1); 
    }
    
    if (m_isRunning) {
        return QString(); 
    }
    
    return m_process ? m_process->readAllStandardOutput() : QString();
}

int ShellProcess::exitCode() const
{
    return m_process ? m_process->exitCode() : -1;
}

QString ShellProcess::errorOutput() const
{
    return m_process ? m_process->readAllStandardError() : QString();
}

void ShellProcess::setupProcessConnections()
{
    if (!m_process) return;
    
    connect(m_process, &QProcess::started, this, &ShellProcess::onProcessStarted);
    connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &ShellProcess::onProcessFinished);
    connect(m_process, &QProcess::errorOccurred, this, &ShellProcess::onProcessErrorOccurred);
    connect(m_process, &QProcess::readyReadStandardOutput, this, &ShellProcess::onReadyReadStandardOutput);
    connect(m_process, &QProcess::readyReadStandardError, this, &ShellProcess::onReadyReadStandardError);
}

void ShellProcess::cleanupProcess()
{
    if (m_killTimer) {
        m_killTimer->stop();
        disconnect(m_killTimer, &QTimer::timeout, this, &ShellProcess::onKillTimeout);
    }
    m_isRunning = false;
}

void ShellProcess::onProcessStarted()
{
    qLog("ShellProcess") << "Script started successfully";
    emit scriptStarted();
}

void ShellProcess::onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    cleanupProcess();
    
    bool success = (exitStatus == QProcess::NormalExit && exitCode == 0);
    qLog("ShellProcess") << "Script finished with exit code:" << exitCode << "Success:" << success;
    
    emit scriptFinished(exitCode, success);
}

void ShellProcess::onProcessErrorOccurred(QProcess::ProcessError error)
{
    QString errorMsg;
    switch (error) {
        case QProcess::FailedToStart:
            errorMsg = "Failed to start script";
            break;
        case QProcess::Crashed:
            errorMsg = "Script crashed";
            break;
        case QProcess::Timedout:
            errorMsg = "Script timed out";
            break;
        case QProcess::WriteError:
            errorMsg = "Write error occurred";
            break;
        case QProcess::ReadError:
            errorMsg = "Read error occurred";
            break;
        default:
            errorMsg = "Unknown error occurred";
            break;
    }
    
    qWarning() << "Script error:" << errorMsg;
    emit errorReceived(errorMsg);
    emit scriptFinished(-1, false);
    cleanupProcess();
}

void ShellProcess::onReadyReadStandardOutput()
{
    if (m_process) {
        QString output = m_process->readAllStandardOutput();
        if (!output.isEmpty()) {
            emit outputReceived(output);
        }
    }
}

void ShellProcess::onReadyReadStandardError()
{
    if (m_process) {
        QString error = m_process->readAllStandardError();
        if (!error.isEmpty()) {
            emit errorReceived(error);
        }
    }
}

void ShellProcess::onKillTimeout()
{
    qLog("ShellProcess") << "Graceful stop timeout, force killing script";
    if (m_process && m_isRunning) {
        m_process->kill();
        m_isRunning = false;
    }
}
