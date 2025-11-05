#include "shell_script_executor.h"
#include "src/models/script_model.h"
#include "src/helpers/process/base/process_manager.h"
#include "src/core/detection/script_language_detector.h"
#include <QFileInfo>
#include <QDebug>
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>
#include "src/core/utils/logger.h"

ShellScriptExecutor::ShellScriptExecutor(QObject *parent)
    : ProcessExecutor{parent}
{
}

void ShellScriptExecutor::start(const ScriptModel* script)
{
    
    QString scriptPath = getScriptPath(script);
    if (script->scriptType == "external") {
        makeScriptExecutable(scriptPath);
    }
    
    
    ProcessExecutor::start(script);
}

QString ShellScriptExecutor::detectInterpreter(const ScriptModel* script)
{
    
    if (!script->interpreterPath.isEmpty()) {
        if (isExecutable(script->interpreterPath)) {
            return script->interpreterPath;
        }
    }
    
    
    QString content;
    if (script->scriptType == "internal") {
        content = script->scriptContent;
    } else {
        QFile file(script->path);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream in(&file);
            content = in.read(1024); 
            file.close();
        }
    }
    
    if (!content.isEmpty()) {
        ScriptLanguageDetector detector;
        QString shebang = detector.parseShebang(content);
        if (!shebang.isEmpty()) {
            QString interpreter = detector.extractInterpreterFromShebang(shebang);
            if (!interpreter.isEmpty()) {
                QString fullPath = findExecutable(interpreter);
                if (!fullPath.isEmpty()) {
                    return fullPath;
                }
            }
        }
    }
    
    
    QString language = script->language.toLower();
    if (language == "bash" || language == "sh") {
        return findExecutable("bash");
    } else if (language == "zsh") {
        return findExecutable("zsh");
    } else if (language == "fish") {
        return findExecutable("fish");
    }
    
    
    return findExecutable("bash");
}

QStringList ShellScriptExecutor::buildCommand(const ScriptModel* script)
{
    QStringList args;
    
    
    if (script->launchMode == "custom") {
        
        qLog("ShellScriptExecutor") << "Custom launch mode detected";
        QStringList parsed = parseCommandLine(script->launchCommand);
        if (parsed.size() > 1) {
            
            parsed.removeFirst();
            args = parsed;
        }
    } else {
        
        qLog("ShellScriptExecutor") << "Auto launch mode detected";
        args << m_scriptPath;
        
        qLog("ShellScriptExecutor") << "Runtime params empty?" << m_runtimeParameters.isEmpty();
        qLog("ShellScriptExecutor") << "Script hasParameters?" << script->hasParameters();
        
        
        if (!m_runtimeParameters.isEmpty() && script->hasParameters()) {
            QVariantList paramDefs = script->getParameterDefinitions();
            QString paramStyle = script->parameterStyle.isEmpty() ? "positional" : script->parameterStyle;
            qLog("ShellScriptExecutor") << "Auto mode - formatting parameters with style:" << paramStyle;
            qLog("ShellScriptExecutor") << "Parameter definitions count:" << paramDefs.size();
            qLog("ShellScriptExecutor") << "Runtime parameters:" << m_runtimeParameters;
            QStringList formattedParams = formatParameters(
                paramDefs, 
                m_runtimeParameters, 
                paramStyle
            );
            args.append(formattedParams);
            qLog("ShellScriptExecutor") << "Auto mode - appended formatted parameters:" << formattedParams;
        }
        
        else if (!script->parameters.isEmpty() && !script->hasParameters()) {
            qLog("ShellScriptExecutor") << "Using legacy parameters string";
            args << parseParameters(script->parameters);
        }
    }
    
    return args;
}

bool ShellScriptExecutor::isExecutableScript(const QString& path)
{
    QFileInfo fileInfo(path);
    return fileInfo.exists() && fileInfo.isFile() && fileInfo.isExecutable();
}

void ShellScriptExecutor::makeScriptExecutable(const QString& path)
{
    if (isExecutableScript(path)) {
        return; 
    }
    
    QFile file(path);
    if (file.exists()) {
        
        QFile::Permissions permissions = file.permissions();
        permissions |= QFile::ExeUser | QFile::ExeGroup | QFile::ExeOther;
        file.setPermissions(permissions);
        
        qLog("ShellScriptExecutor") << "Made script executable:" << path;
    }
}
