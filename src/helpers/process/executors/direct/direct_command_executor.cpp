#include "direct_command_executor.h"
#include "src/models/script_model.h"
#include "src/core/utils/logger.h"

DirectCommandExecutor::DirectCommandExecutor(QObject* parent, int killTimeout)
    : ProcessExecutor(parent)
{
    m_killTimeout = killTimeout;
    m_killTimer->setInterval(m_killTimeout);
}

QString DirectCommandExecutor::detectInterpreter(const ScriptModel* script)
{
    if (!script || script->launchCommand.isEmpty()) {
        return QString();
    }
    
    QString command = script->launchCommand.trimmed();
    QStringList parts = parseCommandLine(command);
    
    if (parts.isEmpty()) {
        return QString();
    }
    
    
    return parts.first();
}

QStringList DirectCommandExecutor::buildCommand(const ScriptModel* script)
{
    if (!script || script->launchCommand.isEmpty()) {
        return QStringList();
    }
    
    QString command = script->launchCommand.trimmed();
    QStringList parts = parseCommandLine(command);
    
    QStringList args;
    if (parts.size() > 1) {
        
        args = parts.mid(1);
    }
    
    
    if (!m_runtimeParameters.isEmpty() && script->hasParameters()) {
        QVariantList paramDefs = script->getParameterDefinitions();
        
        
        QString paramStyle = script->parameterStyle;
        if (paramStyle.isEmpty()) {
            paramStyle = "positional";
            qLog("DirectCommandExecutor") << "Parameter style empty, defaulting to 'positional'";
        }
        
        qLog("DirectCommandExecutor") << "Runtime params:" << m_runtimeParameters;
        qLog("DirectCommandExecutor") << "Param defs count:" << paramDefs.size();
        qLog("DirectCommandExecutor") << "Parameter style:" << paramStyle;
        
        QStringList formattedParams = formatParameters(
            paramDefs, 
            m_runtimeParameters, 
            paramStyle
        );
        args.append(formattedParams);
        qLog("DirectCommandExecutor") << "Appended formatted parameters:" << formattedParams;
    } else {
        qLog("DirectCommandExecutor") << "Runtime params empty:" << m_runtimeParameters.isEmpty() 
                                       << "Has params:" << script->hasParameters();
    }
    
    return args;
}

