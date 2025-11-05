#include "python_script_executor.h"
#include "src/models/script_model.h"
#include "src/core/detection/interpreter_manager.h"
#include "src/core/detection/script_language_detector.h"
#include <QFileInfo>
#include <QDebug>
#include <QFile>
#include <QTextStream>
#include "src/core/utils/logger.h"

PythonScriptExecutor::PythonScriptExecutor(QObject *parent)
    : ProcessExecutor{parent}
{
}

QString PythonScriptExecutor::detectInterpreter(const ScriptModel* script)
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
            if (!interpreter.isEmpty() && (interpreter.contains("python"))) {
                QString fullPath = findExecutable(interpreter);
                if (!fullPath.isEmpty()) {
                    return fullPath;
                }
            }
        }
    }
    
    
    InterpreterManager manager;
    InterpreterManager::InterpreterInfo info = manager.detectInterpreter("python");
    if (info.isValid) {
        return info.path;
    }
    
    
    QStringList pythonPaths = {
        "python3", "python", "/usr/bin/python3", "/usr/bin/python",
        "/usr/local/bin/python3", "/usr/local/bin/python",
        "/opt/homebrew/bin/python3"
    };
    
    for (const QString& path : pythonPaths) {
        QString fullPath = findExecutable(path);
        if (!fullPath.isEmpty()) {
            return fullPath;
        }
    }
    
    return QString();
}

QStringList PythonScriptExecutor::buildCommand(const ScriptModel* script)
{
    QStringList args;
    
    
    if (!script->launchCommand.isEmpty()) {
        QStringList parsed = parseCommandLine(script->launchCommand);
        if (parsed.size() > 1) {
            
            parsed.removeFirst();
            args = parsed;
        }
    } else {
        
        args << m_scriptPath;
    }
    
    
    if (!m_runtimeParameters.isEmpty() && script->hasParameters()) {
        QVariantList paramDefs = script->getParameterDefinitions();
        QString paramStyle = script->parameterStyle.isEmpty() ? "positional" : script->parameterStyle;
        QStringList formattedParams = formatParameters(
            paramDefs, 
            m_runtimeParameters, 
            paramStyle
        );
        args.append(formattedParams);
        qLog("PythonScriptExecutor") << "Appended formatted parameters:" << formattedParams;
    }
    
    else if (!script->parameters.isEmpty() && !script->hasParameters()) {
        args << parseParameters(script->parameters);
    }
    
    return args;
}

bool PythonScriptExecutor::validatePythonScript(const ScriptModel* script) const
{
    if (!ProcessExecutor::validateScript(script)) {
        return false;
    }
    
    
    
    
    return true;
}
