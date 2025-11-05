#include "ansible_script_executor.h"
#include "src/models/script_model.h"
#include "src/core/detection/interpreter_manager.h"
#include <QFileInfo>
#include <QDebug>
#include <QFile>
#include <QTextStream>
#include <QDir>
#include "src/core/utils/logger.h"

AnsibleScriptExecutor::AnsibleScriptExecutor(QObject *parent)
    : ProcessExecutor{parent}
{
}

QString AnsibleScriptExecutor::detectInterpreter(const ScriptModel* script)
{
    
    if (!script->interpreterPath.isEmpty()) {
        if (isExecutable(script->interpreterPath)) {
            return script->interpreterPath;
        }
    }
    
    
    InterpreterManager manager;
    InterpreterManager::InterpreterInfo info = manager.detectInterpreter("ansible");
    if (info.isValid) {
        return info.path;
    }
    
    
    QStringList ansiblePaths = {
        "ansible-playbook", "/usr/bin/ansible-playbook", "/usr/local/bin/ansible-playbook",
        "/opt/homebrew/bin/ansible-playbook"
    };
    
    for (const QString& path : ansiblePaths) {
        QString fullPath = findExecutable(path);
        if (!fullPath.isEmpty()) {
            return fullPath;
        }
    }
    
    return QString();
}

QStringList AnsibleScriptExecutor::buildCommand(const ScriptModel* script)
{
    QStringList args;
    
    
    if (!script->launchCommand.isEmpty()) {
        QStringList parsed = parseCommandLine(script->launchCommand);
        if (parsed.size() > 1) {
            
            parsed.removeFirst();
            args = parsed;
        }
    } else {
        
        args << getAnsibleCommonOptions();
        
        
        args << m_scriptPath;
    }
    
    
    if (!m_runtimeParameters.isEmpty() && script->hasParameters()) {
        QVariantList paramDefs = script->getParameterDefinitions();
        QString paramStyle = script->parameterStyle.isEmpty() ? "ansible" : script->parameterStyle;
        QStringList formattedParams = formatParameters(
            paramDefs, 
            m_runtimeParameters, 
            paramStyle
        );
        args.append(formattedParams);
        qLog("AnsibleScriptExecutor") << "Appended formatted parameters:" << formattedParams;
    }
    
    else if (!script->parameters.isEmpty() && !script->hasParameters()) {
        args << parseParameters(script->parameters);
    }
    
    return args;
}

bool AnsibleScriptExecutor::validateAnsiblePlaybook(const ScriptModel* script) const
{
    if (!ProcessExecutor::validateScript(script)) {
        return false;
    }
    
    
    QString scriptPath = getScriptPath(script);
    QFileInfo fileInfo(scriptPath);
    
    
    if (!fileInfo.suffix().toLower().contains("yml") && !fileInfo.suffix().toLower().contains("yaml")) {
        return false;
    }
    
    
    
    
    return true;
}

QStringList AnsibleScriptExecutor::getAnsibleCommonOptions() const
{
    QStringList options;
    
    
    options << "-v"; 
    options << "--diff"; 
    
    return options;
}
