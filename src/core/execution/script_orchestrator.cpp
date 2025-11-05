#include "script_orchestrator.h"
#include "src/models/script_model.h"
#include "src/helpers/process/executors/process_executor.h"
#include "src/helpers/process/executors/process_executor_factory.h"
#include "src/core/execution/parameter_extractor.h"
#include "src/core/storage/script_storage_manager.h"
#include "src/core/utils/logger.h"
#include "src/core/utils.h"
#include "src/core/database/storage_service.h"
#include <QFileInfo>
#include <QDateTime>
#include <QSqlQuery>
#include <QSqlError>
#include <QUuid>

ScriptOrchestrator::ScriptOrchestrator(QObject *parent)
    : QObject{parent}
{
    qLog("ScriptOrchestrator") << "Initialized";
}

ScriptOrchestrator::~ScriptOrchestrator()
{
    
    for (auto it = m_runningExecutions.begin(); it != m_runningExecutions.end(); ++it) {
        ExecutionContext* context = it.value();
        if (context) {
            if (context->executor) {
                context->executor->stop(false); 
                context->executor->deleteLater();
            }
            delete context;
        }
    }
    m_runningExecutions.clear();
}

QString ScriptOrchestrator::getScriptKey(const QString& scriptPath) const
{
    
    return QFileInfo(scriptPath).absoluteFilePath();
}

void ScriptOrchestrator::startScript(ScriptModel* scriptModel, bool skipAutoOpen)
{
    if (!scriptModel) {
        qWarning() << "Script model is null";
        return;
    }
    
    qLog("ScriptOrchestrator") << "Starting script asynchronously:" << scriptModel->alias << "(skipAutoOpen:" << skipAutoOpen << ")";

    
    if (scriptModel->scriptType == "internal") {
        if (!ensureInternalScriptFile(scriptModel)) {
            emit scriptError(scriptModel->path, "Failed to create internal script file");
            return;
        }
    }

    QString localPath = Utils::localFilePath(scriptModel->path);
    QString scriptKey = getScriptKey(localPath);
    
    
    if (m_runningExecutions.contains(scriptKey)) {
        ExecutionContext* existingContext = m_runningExecutions[scriptKey];
        if (existingContext && existingContext->executor && existingContext->isRunning) {
            
            qLog("ScriptOrchestrator") << "Script is already running, queueing execution:" << localPath;
            queueScript(scriptModel, QVariantMap());
            return;
        }
        
        if (existingContext) {
            delete existingContext;
        }
        m_runningExecutions.remove(scriptKey);
    }
    
    
    ProcessExecutor* executor = createExecutorForScript(scriptModel);
    if (!executor) {
        emit scriptError(localPath, "Failed to create executor for script");
        return;
    }
    
    
    ExecutionContext* context = new ExecutionContext();
    context->executor = executor;
    context->scriptPath = localPath;
    context->scriptAlias = scriptModel->alias;
    context->startTime = QDateTime::currentDateTime();
    context->isRunning = false;
    
    
    m_runningExecutions[scriptKey] = context;
    
    
    connect(executor, &ProcessExecutor::started, this, &ScriptOrchestrator::onExecutorStarted);
    connect(executor, &ProcessExecutor::outputReceived, this, &ScriptOrchestrator::onExecutorOutput);
    connect(executor, &ProcessExecutor::errorReceived, this, &ScriptOrchestrator::onExecutorError);
    connect(executor, &ProcessExecutor::finished, this, &ScriptOrchestrator::onExecutorFinished);
    
    
    executor->setUsePty(true);
    
    
    executor->prepareCommand(scriptModel);
    QString executedCommand = executor->getFullCommandString();
    context->executedCommand = executedCommand;
    qLog("ScriptOrchestrator") << "Full executed command:" << executedCommand;
    
    
    bool shouldShow = skipAutoOpen ? false : scriptModel->autoOpenOutput;
    qLog("ScriptOrchestrator") << "Opening output window for:" << scriptModel->alias << "(autoOpen:" << scriptModel->autoOpenOutput << ", skipAutoOpen:" << skipAutoOpen << ", shouldShow:" << shouldShow << ")";
    emit openOutputWindow(localPath, scriptModel->alias, executedCommand, shouldShow);
    
    
    qLog("ScriptOrchestrator") << "Starting executor with PTY support";
    executor->start(scriptModel);
}

void ScriptOrchestrator::startScriptWithParameters(ScriptModel* scriptModel, const QVariantMap& parameters, bool skipAutoOpen)
{
    if (!scriptModel) {
        qWarning() << "Script model is null";
        return;
    }
    
    qLog("ScriptOrchestrator") << "startScriptWithParameters called with" << parameters.size() << "parameters" << "(skipAutoOpen:" << skipAutoOpen << ")";
    
    QString originalPath = scriptModel->path;
    QString originalLaunchCommand = scriptModel->launchCommand;
    QString localPath = Utils::localFilePath(scriptModel->path);
    QString scriptKey = getScriptKey(localPath);
    
    
    if (m_runningExecutions.contains(scriptKey)) {
        ExecutionContext* existingContext = m_runningExecutions[scriptKey];
        if (existingContext && existingContext->executor && existingContext->isRunning) {
            
            qLog("ScriptOrchestrator") << "Script is already running, queueing execution with parameters:" << localPath;
            queueScript(scriptModel, parameters);
            return;
        }
        
        if (existingContext) {
            delete existingContext;
        }
        m_runningExecutions.remove(scriptKey);
    }
    
    
    if (scriptModel->launchMode == "custom") {
        
        ParameterExtractor extractor;
        QString injectedCommand = extractor.injectParameters(originalLaunchCommand, parameters);
        scriptModel->launchCommand = injectedCommand;
        qLog("ScriptOrchestrator") << "Custom mode - injected launch command:" << injectedCommand;
    }
    
    
    
    ProcessExecutor* executor = createExecutorForScript(scriptModel);
    if (!executor) {
        qWarning() << "Failed to create executor for script:" << scriptModel->path;
        emit scriptError(localPath, "Failed to create executor for script");
        scriptModel->launchCommand = originalLaunchCommand; 
        return;
    }
    
    
    executor->setRuntimeParameters(parameters);
    qLog("ScriptOrchestrator") << "Set runtime parameters on executor:" << parameters;
    qLog("ScriptOrchestrator") << "Script has parameters:" << scriptModel->hasParameters();
    qLog("ScriptOrchestrator") << "Script parameters:" << scriptModel->parameters;
    qLog("ScriptOrchestrator") << "Script parameter style:" << scriptModel->parameterStyle;
    
    
    ExecutionContext* context = new ExecutionContext();
    context->executor = executor;
    context->scriptPath = localPath;
    context->scriptAlias = scriptModel->alias;
    context->startTime = QDateTime::currentDateTime();
    context->isRunning = false;
    
    
    m_runningExecutions[scriptKey] = context;
    
    
    connect(executor, &ProcessExecutor::started, this, &ScriptOrchestrator::onExecutorStarted);
    connect(executor, &ProcessExecutor::outputReceived, this, &ScriptOrchestrator::onExecutorOutput);
    connect(executor, &ProcessExecutor::errorReceived, this, &ScriptOrchestrator::onExecutorError);
    connect(executor, &ProcessExecutor::finished, this, &ScriptOrchestrator::onExecutorFinished);
    
    
    executor->setUsePty(true);
    
    
    executor->prepareCommand(scriptModel);
    QString executedCommand = executor->getFullCommandString();
    context->executedCommand = executedCommand;
    qLog("ScriptOrchestrator") << "Full executed command:" << executedCommand;
    
    
    bool shouldShow = skipAutoOpen ? false : scriptModel->autoOpenOutput;
    qLog("ScriptOrchestrator") << "Opening output window for:" << scriptModel->alias << "(autoOpen:" << scriptModel->autoOpenOutput << ", skipAutoOpen:" << skipAutoOpen << ", shouldShow:" << shouldShow << ")";
    emit openOutputWindow(localPath, scriptModel->alias, executedCommand, shouldShow);
    
    
    scriptModel->launchCommand = originalLaunchCommand;
    
    
    qLog("ScriptOrchestrator") << "Starting executor with PTY support";
    executor->start(scriptModel);
}

void ScriptOrchestrator::stopScript(const QString& scriptPath)
{
    QString localPath = Utils::localFilePath(scriptPath);
    QString scriptKey = getScriptKey(localPath);
    
    if (m_runningExecutions.contains(scriptKey)) {
        ExecutionContext* context = m_runningExecutions[scriptKey];
        if (context && context->executor) {
            qLog("ScriptOrchestrator") << "Stopping script:" << localPath;
            context->executor->stop(true); 
        }
    } else {
        qWarning() << "Script not found in running executions:" << localPath;
    }
}

void ScriptOrchestrator::stopAllScripts()
{
    if (m_runningExecutions.isEmpty()) {
        return;
    }
    
    qLog("ScriptOrchestrator") << "Stopping" << m_runningExecutions.size() << "running scripts...";
    
    
    QStringList scriptKeys = m_runningExecutions.keys();
    
    for (const QString& scriptKey : scriptKeys) {
        ExecutionContext* context = m_runningExecutions.value(scriptKey);
        if (context && context->executor && context->executor->isRunning()) {
            qLog("ScriptOrchestrator") << "Stopping script:" << scriptKey;
            context->executor->stop(true);  
        }
    }
}

bool ScriptOrchestrator::isScriptRunning(const QString& scriptPath)
{
    QString localPath = Utils::localFilePath(scriptPath);
    QString scriptKey = getScriptKey(localPath);
    
    if (m_runningExecutions.contains(scriptKey)) {
        ExecutionContext* context = m_runningExecutions[scriptKey];
        return context && context->executor && context->executor->isRunning();
    }
    return false;
}

QStringList ScriptOrchestrator::getLogs(const QString& scriptPath) const
{
    QString localPath = Utils::localFilePath(scriptPath);
    QString scriptKey = getScriptKey(localPath);
    
    if (m_runningExecutions.contains(scriptKey)) {
        ExecutionContext* context = m_runningExecutions[scriptKey];
        if (context) {
            return context->logs;
        }
    }
    
    return QStringList();
}

void ScriptOrchestrator::clearLogs(const QString& scriptPath)
{
    QString localPath = Utils::localFilePath(scriptPath);
    QString scriptKey = getScriptKey(localPath);
    
    if (m_runningExecutions.contains(scriptKey)) {
        ExecutionContext* context = m_runningExecutions[scriptKey];
        if (context) {
            context->logs.clear();
            qLog("ScriptOrchestrator") << "Cleared logs for:" << scriptPath;
        }
    }
}

QString ScriptOrchestrator::getExecutedCommand(const QString& scriptPath) const
{
    QString localPath = Utils::localFilePath(scriptPath);
    QString scriptKey = getScriptKey(localPath);
    
    if (m_runningExecutions.contains(scriptKey)) {
        ExecutionContext* context = m_runningExecutions[scriptKey];
        if (context) {
            return context->executedCommand;
        }
    }
    
    return QString();
}

QDateTime ScriptOrchestrator::getStartTime(const QString& scriptPath) const
{
    QString localPath = Utils::localFilePath(scriptPath);
    QString scriptKey = getScriptKey(localPath);
    
    if (m_runningExecutions.contains(scriptKey)) {
        ExecutionContext* context = m_runningExecutions[scriptKey];
        if (context) {
            return context->startTime;
        }
    }
    
    return QDateTime();
}

void ScriptOrchestrator::onExecutorStarted()
{
    ProcessExecutor* executor = qobject_cast<ProcessExecutor*>(sender());
    if (!executor) {
        return;
    }
    
    
    for (auto it = m_runningExecutions.begin(); it != m_runningExecutions.end(); ++it) {
        ExecutionContext* context = it.value();
        if (context && context->executor == executor) {
            context->isRunning = true;
            QString scriptPath = context->scriptPath;
            
            qLog("ScriptOrchestrator") << "Script started:" << scriptPath;
            emit scriptStarted(scriptPath);
            emit scriptRunningStateChanged(scriptPath, true);
            
            
            if (executor->usesPty()) {
                int masterFd = executor->getPtyMasterFd();
                qLog("ScriptOrchestrator") << "Emitting PTY master FD:" << masterFd << "for script:" << scriptPath;
                emit scriptPtyMasterFd(scriptPath, masterFd);
            }
            break;
        }
    }
}

void ScriptOrchestrator::onExecutorOutput(const QString& output)
{
    ProcessExecutor* executor = qobject_cast<ProcessExecutor*>(sender());
    if (!executor) {
        return;
    }
    
    
    for (auto it = m_runningExecutions.begin(); it != m_runningExecutions.end(); ++it) {
        ExecutionContext* context = it.value();
        if (context && context->executor == executor) {
            QString scriptPath = context->scriptPath;
            
            
            appendLog(scriptPath, output);
            
            
            qLog("ScriptOrchestrator") << "Script output:" << scriptPath << "->" << output;
            emit scriptOutput(scriptPath, output);
            break;
        }
    }
}

void ScriptOrchestrator::onExecutorError(const QString& error)
{
    ProcessExecutor* executor = qobject_cast<ProcessExecutor*>(sender());
    if (!executor) {
        return;
    }
    
    
    for (auto it = m_runningExecutions.begin(); it != m_runningExecutions.end(); ++it) {
        ExecutionContext* context = it.value();
        if (context && context->executor == executor) {
            QString scriptPath = context->scriptPath;
            
            
            appendLog(scriptPath, error);
            
            
            qWarning() << "Script error:" << scriptPath << "Error:" << error;
            emit scriptError(scriptPath, error);
            break;
        }
    }
}

void ScriptOrchestrator::onExecutorFinished(bool success)
{
    ProcessExecutor* executor = qobject_cast<ProcessExecutor*>(sender());
    if (!executor) {
        return;
    }
    
    
    QString scriptPath;
    QString scriptKey;
    
    for (auto it = m_runningExecutions.begin(); it != m_runningExecutions.end(); ++it) {
        ExecutionContext* context = it.value();
        if (context && context->executor == executor) {
            scriptPath = context->scriptPath;
            scriptKey = it.key();
            context->isRunning = false;
            break;
        }
    }
    
    if (scriptPath.isEmpty()) {
        return;
    }
    
    qLog("ScriptOrchestrator") << "Script finished:" << scriptPath << "Success:" << success;
    
    
    updateLastRunTime(scriptPath);
    
    
    if (m_runningExecutions.contains(scriptKey)) {
        ExecutionContext* context = m_runningExecutions[scriptKey];
        if (context && context->executor) {
            context->executor->deleteLater();
            context->executor = nullptr;
        }
        
        
    }
    
    emit scriptFinished(scriptPath, success);
    emit scriptRunningStateChanged(scriptPath, false);
    
    
    processQueue(scriptPath);
}

void ScriptOrchestrator::appendLog(const QString& scriptPath, const QString& text)
{
    QString scriptKey = getScriptKey(scriptPath);
    
    if (m_runningExecutions.contains(scriptKey)) {
        ExecutionContext* context = m_runningExecutions[scriptKey];
        if (context) {
            
            QStringList lines = text.split('\n');
            for (const QString& line : lines) {
                if (!line.isEmpty() || context->logs.isEmpty() || !context->logs.last().isEmpty()) {
                    context->logs.append(line);
                }
            }
        }
    }
}

ProcessExecutor* ScriptOrchestrator::createExecutorForScript(ScriptModel* script)
{
    return ProcessExecutorFactory::createExecutor(script);
}

bool ScriptOrchestrator::ensureInternalScriptFile(ScriptModel* script)
{
    if (!script || script->scriptType != "internal") {
        return false;
    }
    
    if (script->scriptContent.isEmpty()) {
        qWarning() << "Internal script content is empty";
        return false;
    }
    
    
    ScriptStorageManager storageManager;
    
    
    QString filePath = script->path;
    if (filePath.isEmpty()) {
        
        QString uuid = QUuid::createUuid().toString(QUuid::WithoutBraces);
        filePath = storageManager.getScriptFilePath(uuid, script->language);
        script->path = filePath;
    }
    
    
    return storageManager.ensureScriptFile(script->path, script->scriptContent, script->language);
}

void ScriptOrchestrator::updateLastRunTime(const QString& scriptPath)
{
    try {
        StorageService& storageService = Utils::getStorageService();
        
        
        QString currentTime = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
        
        
        QString updateQuery = "UPDATE scripts SET last_run_time = ? WHERE path = ?";
        QSqlQuery query;
        query.prepare(updateQuery);
        query.addBindValue(currentTime);
        query.addBindValue(scriptPath);
        
        if (query.exec()) {
            qLog("ScriptOrchestrator") << "Updated last run time for script:" << scriptPath << "to" << currentTime;
        } else {
            qWarning() << "Failed to update last run time:" << query.lastError().text();
        }
    } catch (const std::exception& e) {
        qWarning() << "Error updating last run time:" << e.what();
    }
}

void ScriptOrchestrator::queueScript(ScriptModel* scriptModel, const QVariantMap& parameters)
{
    if (!scriptModel) {
        qWarning() << "Cannot queue: script model is null";
        return;
    }
    
    QString localPath = Utils::localFilePath(scriptModel->path);
    QString scriptKey = getScriptKey(localPath);
    
    
    if (m_scriptQueues[scriptKey].size() >= MAX_QUEUE_SIZE) {
        qWarning() << "Queue is full for script:" << localPath << "- dropping execution request";
        emit scriptError(localPath, "Queue is full - execution dropped");
        return;
    }
    
    
    QueuedExecution queuedExec;
    queuedExec.scriptModel = scriptModel;
    queuedExec.parameters = parameters;
    queuedExec.queuedTime = QDateTime::currentDateTime();
    
    
    m_scriptQueues[scriptKey].enqueue(queuedExec);
    int position = m_scriptQueues[scriptKey].size();
    
    qLog("ScriptOrchestrator") << "Queued execution for:" << localPath << "at position:" << position;
    emit scriptQueued(localPath, position);
}

int ScriptOrchestrator::getQueueLength(const QString& scriptPath) const
{
    QString localPath = Utils::localFilePath(scriptPath);
    QString scriptKey = getScriptKey(localPath);
    
    if (m_scriptQueues.contains(scriptKey)) {
        return m_scriptQueues[scriptKey].size();
    }
    return 0;
}

void ScriptOrchestrator::clearQueue(const QString& scriptPath)
{
    QString localPath = Utils::localFilePath(scriptPath);
    QString scriptKey = getScriptKey(localPath);
    
    if (m_scriptQueues.contains(scriptKey)) {
        m_scriptQueues[scriptKey].clear();
        qLog("ScriptOrchestrator") << "Cleared queue for:" << localPath;
    }
}

void ScriptOrchestrator::processQueue(const QString& scriptPath)
{
    QString scriptKey = getScriptKey(scriptPath);
    
    
    if (!m_scriptQueues.contains(scriptKey) || m_scriptQueues[scriptKey].isEmpty()) {
        return;
    }
    
    
    QueuedExecution nextExec = m_scriptQueues[scriptKey].dequeue();
    
    qLog("ScriptOrchestrator") << "Processing queued execution for:" << scriptPath 
                               << "- Queue size remaining:" << m_scriptQueues[scriptKey].size();
    
    
    if (nextExec.parameters.isEmpty()) {
        startScript(nextExec.scriptModel);
    } else {
        startScriptWithParameters(nextExec.scriptModel, nextExec.parameters);
    }
}

