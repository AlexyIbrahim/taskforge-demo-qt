#include "command_validator.h"
#include "src/core/utils/logger.h"
#include <QProcess>
#include <QFileInfo>
#include <QStandardPaths>


const QSet<QString> CommandValidator::KNOWN_EXECUTABLES = {
    "bash", "sh", "zsh", "fish",
    "python", "python2", "python3",
    "node", "npm", "npx",
    "ruby", "gem",
    "perl",
    "php",
    "java", "javac",
    "go",
    "cargo", "rust",
    "ansible", "ansible-playbook",
    "docker", "docker-compose",
    "kubectl",
    "git",
    "curl", "wget",
    "ssh", "scp",
    "ls", "cat", "echo", "grep", "awk", "sed",
    "make", "cmake",
    "gcc", "g++", "clang", "rclone"
};

bool CommandValidator::isMultiline(const QString& command)
{
    return command.trimmed().contains('\n');
}

bool CommandValidator::hasShebang(const QString& command)
{
    return command.trimmed().startsWith("#!");
}

bool CommandValidator::looksLikeScriptContent(const QString& command)
{
    QString stripped = command.trimmed();
    
    
    if (isMultiline(command) && hasShebang(command)) {
        return true;
    }
    
    
    QStringList lines = stripped.split('\n');
    int lineCount = 0;
    for (const QString& line : lines) {
        if (!line.trimmed().isEmpty()) {
            lineCount++;
        }
    }
    if (lineCount > 5) {
        return true;
    }
    
    
    if (hasShebang(command)) {
        return true;
    }
    
    
    QList<QRegularExpression> functionPatterns = {
        QRegularExpression(R"(function\s+\w+)"),  
        QRegularExpression(R"(def\s+\w+)"),       
        QRegularExpression(R"(class\s+\w+)")      
    };
    
    for (const QRegularExpression& pattern : functionPatterns) {
        if (pattern.match(stripped).hasMatch()) {
            return true;
        }
    }
    
    return false;
}

QPair<bool, QString> CommandValidator::isValidTerminalCommand(const QString& command)
{
    QString stripped = command.trimmed();
    
    if (stripped.isEmpty()) {
        return qMakePair(false, QString("Command cannot be empty"));
    }
    
    
    if (looksLikeScriptContent(command)) {
        if (hasShebang(command)) {
            return qMakePair(false, 
                QString("This looks like script content (starts with #!). Please save as a file first or switch to 'Manual Script' mode."));
        } else if (isMultiline(command)) {
            return qMakePair(false, 
                QString("Multi-line input detected. This looks like script content. Please use 'Manual Script' mode instead."));
        } else {
            return qMakePair(false, 
                QString("This looks like script content. Please use 'Manual Script' mode or save as a file first."));
        }
    }
    
    
    QString firstWord = stripped.split(' ').value(0);
    
    if (firstWord.isEmpty()) {
        return qMakePair(false, QString("Command cannot be empty"));
    }
    
    
    QString executable = firstWord.split('/').last();
    
    
    if (KNOWN_EXECUTABLES.contains(executable.toLower())) {
        return qMakePair(true, QString());
    }
    
    
    if (isExecutableInPath(firstWord)) {
        return qMakePair(true, QString());
    }
    
    
    if (firstWord.startsWith('/') || firstWord.startsWith('~')) {
        return qMakePair(true, QString());
    }
    
    
    if (firstWord.contains('/') || firstWord.startsWith("./")) {
        return qMakePair(true, QString());
    }
    
    
    QString warning = QString("'%1' is not a recognized command. Make sure it's installed and in your PATH.")
                          .arg(executable);
    return qMakePair(true, warning);
}

QVariantMap CommandValidator::validateForDirectMode(const QString& command)
{
    QPair<bool, QString> result = isValidTerminalCommand(command);
    bool isValid = result.first;
    QString message = result.second;
    
    QVariantMap validation;
    
    if (!isValid) {
        validation["is_valid"] = false;
        validation["error"] = message;
        validation["warning"] = QString();
    } else {
        validation["is_valid"] = true;
        validation["error"] = QString();
        validation["warning"] = message;  
    }
    
    return validation;
}

bool CommandValidator::isExecutableInPath(const QString& executable)
{
    
    QString found = QStandardPaths::findExecutable(executable);
    return !found.isEmpty();
}

