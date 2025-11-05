#include "launch_command_parser.h"
#include <QFileInfo>
#include <QDir>
#include <QDebug>
#include <QRegularExpression>
#include "src/core/utils/logger.h"

LaunchCommandParser::LaunchCommandParser(QObject *parent)
    : QObject{parent}
{
}

LaunchCommandParser::ParsedCommand LaunchCommandParser::parse(const QString& launchCommand, const QString& scriptPath)
{
    if (launchCommand.isEmpty()) {
        emit parsingFailed(launchCommand, "Launch command is empty");
        return ParsedCommand();
    }
    
    qLog("LaunchCommandParser") << "Parsing command:" << launchCommand;
    
    ParsedCommand result;
    
    
    if (isInterpreterCommand(launchCommand)) {
        result = parseFullCommand(launchCommand);
    } else {
        
        result = parsePartialCommand(launchCommand, scriptPath);
    }
    
    if (result.isValid) {
        emit commandParsed(launchCommand, result);
    } else {
        emit parsingFailed(launchCommand, "Failed to parse command");
    }
    
    return result;
}

bool LaunchCommandParser::isAbsolutePath(const QString& path)
{
    return QFileInfo(path).isAbsolute();
}

bool LaunchCommandParser::isRelativePath(const QString& path)
{
    return path.startsWith("./") || path.startsWith("../") || (!path.contains("/") && !path.contains("\\"));
}

bool LaunchCommandParser::isExecutablePath(const QString& path)
{
    QFileInfo fileInfo(path);
    return fileInfo.exists() && fileInfo.isFile() && fileInfo.isExecutable();
}

QStringList LaunchCommandParser::splitCommandLine(const QString& command)
{
    QStringList result;
    QString current;
    bool inQuotes = false;
    bool escapeNext = false;
    
    for (int i = 0; i < command.length(); ++i) {
        QChar c = command.at(i);
        
        if (escapeNext) {
            current.append(c);
            escapeNext = false;
            continue;
        }
        
        if (c == '\\') {
            escapeNext = true;
            continue;
        }
        
        if (c == '"' || c == '\'') {
            inQuotes = !inQuotes;
            continue;
        }
        
        if (c == ' ' && !inQuotes) {
            if (!current.isEmpty()) {
                result.append(current);
                current.clear();
            }
        } else {
            current.append(c);
        }
    }
    
    if (!current.isEmpty()) {
        result.append(current);
    }
    
    return result;
}

QString LaunchCommandParser::joinCommandLine(const QStringList& parts)
{
    QStringList quotedParts;
    for (const QString& part : parts) {
        if (part.contains(" ") || part.contains("\"") || part.contains("'")) {
            quotedParts.append("\"" + part + "\"");
        } else {
            quotedParts.append(part);
        }
    }
    return quotedParts.join(" ");
}

bool LaunchCommandParser::validateParsedCommand(const ParsedCommand& parsed) const
{
    if (!parsed.isValid) {
        return false;
    }
    
    
    if (!parsed.interpreter.isEmpty()) {
        if (!isExecutablePath(parsed.interpreter)) {
            return false;
        }
    }
    
    
    if (!parsed.scriptPath.isEmpty()) {
        QFileInfo fileInfo(parsed.scriptPath);
        if (!fileInfo.exists()) {
            return false;
        }
    }
    
    return true;
}

QString LaunchCommandParser::getValidationError(const ParsedCommand& parsed) const
{
    if (!parsed.isValid) {
        return "Parsed command is invalid";
    }
    
    if (!parsed.interpreter.isEmpty() && !isExecutablePath(parsed.interpreter)) {
        return "Interpreter is not executable: " + parsed.interpreter;
    }
    
    if (!parsed.scriptPath.isEmpty()) {
        QFileInfo fileInfo(parsed.scriptPath);
        if (!fileInfo.exists()) {
            return "Script file does not exist: " + parsed.scriptPath;
        }
    }
    
    return QString();
}

LaunchCommandParser::ParsedCommand LaunchCommandParser::parseFullCommand(const QString& command)
{
    QStringList parts = splitCommandLine(command);
    if (parts.isEmpty()) {
        return ParsedCommand();
    }
    
    QString interpreter = parts.first();
    QStringList arguments = parts.mid(1);
    
    
    QString scriptPath;
    QStringList remainingArgs;
    
    for (int i = 0; i < arguments.size(); ++i) {
        const QString& arg = arguments.at(i);
        
        
        if (isAbsolutePath(arg) || isRelativePath(arg)) {
            QFileInfo fileInfo(arg);
            if (fileInfo.exists() && fileInfo.isFile()) {
                scriptPath = normalizePath(arg);
                
                arguments.removeAt(i);
                break;
            }
        }
    }
    
    return ParsedCommand(interpreter, scriptPath, arguments);
}

LaunchCommandParser::ParsedCommand LaunchCommandParser::parsePartialCommand(const QString& command, const QString& scriptPath)
{
    
    QStringList parts = splitCommandLine(command);
    
    if (parts.isEmpty()) {
        return ParsedCommand();
    }
    
    
    QString firstPart = parts.first();
    if (isAbsolutePath(firstPart) || isRelativePath(firstPart)) {
        QFileInfo fileInfo(firstPart);
        if (fileInfo.exists() && fileInfo.isFile()) {
            
            QStringList arguments = parts.mid(1);
            return ParsedCommand(QString(), normalizePath(firstPart), arguments);
        }
    }
    
    
    return ParsedCommand(QString(), scriptPath, parts);
}

QString LaunchCommandParser::extractInterpreter(const QString& command)
{
    QStringList parts = splitCommandLine(command);
    if (parts.isEmpty()) {
        return QString();
    }
    
    QString firstPart = parts.first();
    
    
    if (isInterpreterCommand(command)) {
        return firstPart;
    }
    
    return QString();
}

QString LaunchCommandParser::extractScriptPath(const QString& command, const QString& fallbackPath)
{
    QStringList parts = splitCommandLine(command);
    
    for (const QString& part : parts) {
        if (isAbsolutePath(part) || isRelativePath(part)) {
            QFileInfo fileInfo(part);
            if (fileInfo.exists() && fileInfo.isFile()) {
                return normalizePath(part);
            }
        }
    }
    
    return fallbackPath;
}

QStringList LaunchCommandParser::extractArguments(const QString& command)
{
    QStringList parts = splitCommandLine(command);
    
    
    QStringList arguments;
    bool foundScript = false;
    
    for (int i = 0; i < parts.size(); ++i) {
        const QString& part = parts.at(i);
        
        if (i == 0 && isInterpreterCommand(command)) {
            
            continue;
        }
        
        if (!foundScript && (isAbsolutePath(part) || isRelativePath(part))) {
            QFileInfo fileInfo(part);
            if (fileInfo.exists() && fileInfo.isFile()) {
                
                foundScript = true;
                continue;
            }
        }
        
        arguments.append(part);
    }
    
    return arguments;
}

bool LaunchCommandParser::isInterpreterCommand(const QString& command)
{
    QStringList parts = splitCommandLine(command);
    if (parts.isEmpty()) {
        return false;
    }
    
    QString firstPart = parts.first();
    
    
    QStringList interpreters = {
        "python", "python3", "python2", "bash", "sh", "zsh", "fish",
        "node", "ruby", "perl", "php", "ansible-playbook"
    };
    
    for (const QString& interpreter : interpreters) {
        if (firstPart.contains(interpreter)) {
            return true;
        }
    }
    
    return false;
}

QString LaunchCommandParser::normalizePath(const QString& path)
{
    QFileInfo fileInfo(path);
    return fileInfo.absoluteFilePath();
}
