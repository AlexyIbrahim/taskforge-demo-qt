#include "nodejs_script_executor.h"
#include "src/models/script_model.h"
#include "src/core/detection/script_language_detector.h"
#include "src/core/detection/interpreter_manager.h"
#include "src/core/utils/logger.h"
#include <QFile>
#include <QFileInfo>

NodeJsScriptExecutor::NodeJsScriptExecutor(QObject* parent, int killTimeout)
    : ProcessExecutor(parent)
{
    m_killTimeout = killTimeout;
    m_killTimer->setInterval(m_killTimeout);
}

QString NodeJsScriptExecutor::detectInterpreter(const ScriptModel* script)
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
            content = QString::fromUtf8(file.read(1024));
            file.close();
        }
    }
    
    if (!content.isEmpty()) {
        ScriptLanguageDetector detector;
        QString shebang = detector.parseShebang(content);
        if (!shebang.isEmpty()) {
            QString interpreter = detector.extractInterpreterFromShebang(shebang);
            if (!interpreter.isEmpty() && interpreter.contains("node", Qt::CaseInsensitive)) {
                QString fullPath = findExecutable(interpreter);
                if (!fullPath.isEmpty()) {
                    return fullPath;
                }
            }
        }
    }
    
    
    InterpreterManager manager;
    auto info = manager.detectInterpreter("node");
    if (info.isValid) {
        return info.path;
    }
    
    
    QStringList nodePaths = {
        "node",
        "/usr/bin/node",
        "/usr/local/bin/node",
        "/opt/homebrew/bin/node",
        "/usr/local/opt/node/bin/node"
    };
    
    for (const QString& path : nodePaths) {
        QString fullPath = findExecutable(path);
        if (!fullPath.isEmpty()) {
            return fullPath;
        }
    }
    
    return QString();
}

QStringList NodeJsScriptExecutor::buildCommand(const ScriptModel* script)
{
    QStringList args;
    
    args.append(m_scriptPath);
    
    
    if (!m_runtimeParameters.isEmpty() && script->hasParameters()) {
        QVariantList paramDefs = script->getParameterDefinitions();
        QString paramStyle = script->parameterStyle.isEmpty() ? "positional" : script->parameterStyle;
        QStringList formattedParams = formatParameters(
            paramDefs, 
            m_runtimeParameters, 
            paramStyle
        );
        args.append(formattedParams);
        qLog("NodeJsScriptExecutor") << "Appended formatted parameters:" << formattedParams;
    }
    
    else if (!script->parameters.isEmpty() && !script->hasParameters()) {
        args.append(parseParameters(script->parameters));
    }
    
    return args;
}

bool NodeJsScriptExecutor::checkPackageJson(const QString& scriptPath)
{
    QFileInfo fileInfo(scriptPath);
    QString scriptDir = fileInfo.absolutePath();
    QFileInfo packageJson(scriptDir + "/package.json");
    return packageJson.exists() && packageJson.isFile();
}

