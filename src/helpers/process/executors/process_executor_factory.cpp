#include "process_executor_factory.h"
#include "process_executor.h"
#include "shell/shell_script_executor.h"
#include "python/python_script_executor.h"
#include "ansible/ansible_script_executor.h"
#include "direct/direct_command_executor.h"
#include "nodejs/nodejs_script_executor.h"
#include "src/models/script_model.h"
#include "src/core/detection/script_language_detector.h"
#include <QDebug>
#include "src/core/utils/logger.h"

ProcessExecutorFactory::ProcessExecutorFactory(QObject *parent)
    : QObject{parent}
{
}

ProcessExecutor* ProcessExecutorFactory::createExecutor(const ScriptModel* script)
{
    if (!script) {
        qWarning() << "ProcessExecutorFactory: Script model is null";
        return nullptr;
    }
    
    
    if (script->scriptEntryMode == "direct") {
        qLog("ProcessExecutorFactory") << "Creating DirectCommandExecutor for direct mode";
        return createDirectExecutor(nullptr);
    }
    
    if (!validateScriptForExecution(script)) {
        qWarning() << "ProcessExecutorFactory: Script validation failed:" << getValidationError(script);
        return nullptr;
    }
    
    QString language = detectScriptLanguage(script);
    qLog("ProcessExecutorFactory") << "Creating executor for language:" << language;
    
    ProcessExecutor* executor = nullptr;
    
    if (language == "bash" || language == "sh" || language == "zsh" || language == "fish") {
        executor = createShellExecutor(nullptr);
    } else if (language == "python") {
        executor = createPythonExecutor(nullptr);
    } else if (language == "ansible") {
        executor = createAnsibleExecutor(nullptr);
    } else if (language == "javascript" || language == "node" || language == "nodejs") {
        executor = createNodeJsExecutor(nullptr);
    } else {
        
        executor = createGenericExecutor(nullptr);
    }
    
    if (executor) {
        qLog("ProcessExecutorFactory") << "Successfully created executor for" << language;
    } else {
        qWarning() << "ProcessExecutorFactory: Failed to create executor for" << language;
    }
    
    return executor;
}

QString ProcessExecutorFactory::detectScriptLanguage(const ScriptModel* script)
{
    if (!script) {
        return QString();
    }
    
    
    if (!script->language.isEmpty()) {
        return script->language.toLower();
    }
    
    
    ScriptLanguageDetector detector;
    ScriptLanguageDetector::DetectionResult result;
    
    if (script->scriptType == "internal") {
        result = detector.detectFromContent(script->scriptContent);
    } else {
        result = detector.detectFromFile(script->path);
    }
    
    if (result.isValid) {
        return result.language;
    }
    
    
    if (script->scriptType == "external") {
        QString extension = ScriptLanguageDetector::getFileExtension(script->path);
        ScriptLanguageDetector::DetectionResult extResult = detector.detectFromExtension(extension);
        if (extResult.isValid) {
            return extResult.language;
        }
    }
    
    
    return "bash";
}

bool ProcessExecutorFactory::isInternalScript(const ScriptModel* script)
{
    return script && script->scriptType == "internal";
}

bool ProcessExecutorFactory::isExternalScript(const ScriptModel* script)
{
    return script && script->scriptType == "external";
}

bool ProcessExecutorFactory::validateScriptForExecution(const ScriptModel* script)
{
    if (!script) {
        return false;
    }
    
    
    if (script->scriptType.isEmpty()) {
        return false;
    }
    
    if (script->scriptType == "internal") {
        
        return !script->scriptContent.isEmpty();
    } else if (script->scriptType == "external") {
        
        if (script->path.isEmpty()) {
            return false;
        }
        
        QFileInfo fileInfo(script->path);
        return fileInfo.exists() && fileInfo.isReadable();
    }
    
    return false;
}

QString ProcessExecutorFactory::getValidationError(const ScriptModel* script)
{
    if (!script) {
        return "Script model is null";
    }
    
    if (script->scriptType.isEmpty()) {
        return "Script type is not specified";
    }
    
    if (script->scriptType == "internal") {
        if (script->scriptContent.isEmpty()) {
            return "Internal script content is empty";
        }
    } else if (script->scriptType == "external") {
        if (script->path.isEmpty()) {
            return "External script path is empty";
        }
        
        QFileInfo fileInfo(script->path);
        if (!fileInfo.exists()) {
            return "External script file does not exist: " + script->path;
        }
        
        if (!fileInfo.isReadable()) {
            return "External script file is not readable: " + script->path;
        }
    } else {
        return "Unknown script type: " + script->scriptType;
    }
    
    return QString();
}

ProcessExecutor* ProcessExecutorFactory::createShellExecutor(QObject* parent)
{
    return new ShellScriptExecutor(parent);
}

ProcessExecutor* ProcessExecutorFactory::createPythonExecutor(QObject* parent)
{
    return new PythonScriptExecutor(parent);
}

ProcessExecutor* ProcessExecutorFactory::createAnsibleExecutor(QObject* parent)
{
    return new AnsibleScriptExecutor(parent);
}

ProcessExecutor* ProcessExecutorFactory::createGenericExecutor(QObject* parent)
{
    
    
    qLog("ProcessExecutorFactory") << "Creating generic executor (fallback to shell)";
    return new ShellScriptExecutor(parent);
}

ProcessExecutor* ProcessExecutorFactory::createDirectExecutor(QObject* parent)
{
    return new DirectCommandExecutor(parent);
}

ProcessExecutor* ProcessExecutorFactory::createNodeJsExecutor(QObject* parent)
{
    return new NodeJsScriptExecutor(parent);
}
