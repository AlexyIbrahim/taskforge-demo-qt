#include "interpreter_manager.h"
#include <QDebug>
#include <QProcess>
#include <QStandardPaths>
#include <QDir>
#include <QRegularExpression>
#include "src/core/utils/logger.h"

InterpreterManager::InterpreterManager(QObject *parent)
    : QObject{parent}
{
}

InterpreterManager::InterpreterInfo InterpreterManager::detectInterpreter(const QString& language)
{
    
    if (m_cachedInterpreters.contains(language)) {
        return m_cachedInterpreters[language];
    }

    InterpreterInfo result;
    
    if (language == "python") {
        
        QStringList pythonPaths = getCommonPythonPaths();
        for (const QString& path : pythonPaths) {
            result = validateAndGetInfo(path, language);
            if (result.isValid) {
                break;
            }
        }
    } else if (language == "bash" || language == "zsh" || language == "fish") {
        
        QStringList shellPaths = getCommonShellPaths();
        for (const QString& path : shellPaths) {
            if (path.contains(language)) {
                result = validateAndGetInfo(path, language);
                if (result.isValid) {
                    break;
                }
            }
        }
    } else if (language == "ansible") {
        
        QStringList ansiblePaths = getCommonAnsiblePaths();
        for (const QString& path : ansiblePaths) {
            result = validateAndGetInfo(path, language);
            if (result.isValid) {
                break;
            }
        }
    } else {
        
        auto [isInstalled, programPath] = ProcessManager::commandReachable(language);
        if (isInstalled) {
            result = validateAndGetInfo(programPath.value(), language);
        }
    }

    
    m_cachedInterpreters[language] = result;
    
    if (result.isValid) {
        emit interpreterFound(language, result);
    }
    
    return result;
}

QList<InterpreterManager::InterpreterInfo> InterpreterManager::findPythonVersions()
{
    if (m_cachedVersionLists.contains("python")) {
        return m_cachedVersionLists["python"];
    }

    QList<InterpreterInfo> versions;
    QStringList pythonPaths = getCommonPythonPaths();
    
    for (const QString& path : pythonPaths) {
        InterpreterInfo info = validateAndGetInfo(path, "python");
        if (info.isValid) {
            versions.append(info);
        }
    }
    
    
    QStringList versionedPaths = {
        "/usr/bin/python3.8", "/usr/bin/python3.9", "/usr/bin/python3.10", "/usr/bin/python3.11", "/usr/bin/python3.12",
        "/usr/local/bin/python3.8", "/usr/local/bin/python3.9", "/usr/local/bin/python3.10", "/usr/local/bin/python3.11", "/usr/local/bin/python3.12"
    };
    
    for (const QString& path : versionedPaths) {
        if (QFile::exists(path)) {
            InterpreterInfo info = validateAndGetInfo(path, "python");
            if (info.isValid) {
                versions.append(info);
            }
        }
    }
    
    m_cachedVersionLists["python"] = versions;
    return versions;
}

QList<InterpreterManager::InterpreterInfo> InterpreterManager::findShellInterpreters()
{
    if (m_cachedVersionLists.contains("shell")) {
        return m_cachedVersionLists["shell"];
    }

    QList<InterpreterInfo> interpreters;
    QStringList shellPaths = getCommonShellPaths();
    
    for (const QString& path : shellPaths) {
        InterpreterInfo info = validateAndGetInfo(path, "shell");
        if (info.isValid) {
            interpreters.append(info);
        }
    }
    
    m_cachedVersionLists["shell"] = interpreters;
    return interpreters;
}

QList<InterpreterManager::InterpreterInfo> InterpreterManager::findAnsibleInstallations()
{
    if (m_cachedVersionLists.contains("ansible")) {
        return m_cachedVersionLists["ansible"];
    }

    QList<InterpreterInfo> installations;
    QStringList ansiblePaths = getCommonAnsiblePaths();
    
    for (const QString& path : ansiblePaths) {
        InterpreterInfo info = validateAndGetInfo(path, "ansible");
        if (info.isValid) {
            installations.append(info);
        }
    }
    
    m_cachedVersionLists["ansible"] = installations;
    return installations;
}

bool InterpreterManager::validateInterpreter(const QString& path)
{
    if (path.isEmpty() || !QFile::exists(path)) {
        return false;
    }

    QFileInfo fileInfo(path);
    if (!fileInfo.isExecutable()) {
        return false;
    }

    
    QStringList args = {"--version"};
    QString output = runVersionCommand(path, args);
    
    
    if (output.isEmpty()) {
        args = {"-v"};
        output = runVersionCommand(path, args);
    }
    
    return !output.isEmpty();
}

QString InterpreterManager::getDefaultInterpreter(const QString& language)
{
    InterpreterInfo info = detectInterpreter(language);
    return info.isValid ? info.path : QString();
}

QString InterpreterManager::getInterpreterVersion(const QString& path)
{
    if (path.contains("python")) {
        return getPythonVersion(path);
    } else if (path.contains("node")) {
        return getNodeVersion(path);
    } else if (path.contains("ruby")) {
        return getRubyVersion(path);
    }
    
    
    QStringList args = {"--version"};
    QString output = runVersionCommand(path, args);
    
    if (output.isEmpty()) {
        args = {"-v"};
        output = runVersionCommand(path, args);
    }
    
    return output;
}

QString InterpreterManager::getPythonVersion(const QString& path)
{
    QStringList args = {"--version"};
    QString output = runVersionCommand(path, args);
    
    if (output.isEmpty()) {
        return QString();
    }
    
    
    QRegularExpression versionRegex(R"(Python (\d+\.\d+\.\d+))");
    QRegularExpressionMatch match = versionRegex.match(output);
    
    if (match.hasMatch()) {
        return match.captured(1);
    }
    
    return output;
}

QString InterpreterManager::getNodeVersion(const QString& path)
{
    QStringList args = {"--version"};
    QString output = runVersionCommand(path, args);
    
    if (output.isEmpty()) {
        return QString();
    }
    
    
    QRegularExpression versionRegex(R"(v(\d+\.\d+\.\d+))");
    QRegularExpressionMatch match = versionRegex.match(output);
    
    if (match.hasMatch()) {
        return match.captured(1);
    }
    
    return output;
}

QString InterpreterManager::getRubyVersion(const QString& path)
{
    QStringList args = {"--version"};
    QString output = runVersionCommand(path, args);
    
    if (output.isEmpty()) {
        return QString();
    }
    
    
    QRegularExpression versionRegex(R"(ruby (\d+\.\d+\.\d+))");
    QRegularExpressionMatch match = versionRegex.match(output);
    
    if (match.hasMatch()) {
        return match.captured(1);
    }
    
    return output;
}

InterpreterManager::InterpreterInfo InterpreterManager::validateAndGetInfo(const QString& path, const QString& language)
{
    if (!validateInterpreter(path)) {
        return InterpreterInfo();
    }
    
    QString version = getInterpreterVersion(path);
    return InterpreterInfo(path, version, true, language);
}

QStringList InterpreterManager::getCommonPythonPaths()
{
    QStringList paths;
    
    
    paths << "/usr/bin/python3" << "/usr/bin/python" << "/usr/local/bin/python3" << "/usr/local/bin/python";
    
    
    paths << "/opt/homebrew/bin/python3" << "/usr/local/bin/python3";
    
    
    paths << "python3" << "python";
    
    
    auto [isInstalled, programPath] = ProcessManager::commandReachable("python3");
    if (isInstalled) {
        paths << programPath.value();
    }
    
    auto [isInstalled2, programPath2] = ProcessManager::commandReachable("python");
    if (isInstalled2) {
        paths << programPath2.value();
    }
    
    return paths;
}

QStringList InterpreterManager::getCommonShellPaths()
{
    QStringList paths;
    
    
    paths << "/bin/bash" << "/bin/zsh" << "/bin/sh" << "/usr/bin/bash" << "/usr/bin/zsh";
    paths << "/usr/local/bin/bash" << "/usr/local/bin/zsh";
    paths << "/opt/homebrew/bin/bash" << "/opt/homebrew/bin/zsh";
    
    
    QStringList shells = {"bash", "zsh", "sh", "fish"};
    for (const QString& shell : shells) {
        auto [isInstalled, programPath] = ProcessManager::commandReachable(shell);
        if (isInstalled) {
            paths << programPath.value();
        }
    }
    
    return paths;
}

QStringList InterpreterManager::getCommonAnsiblePaths()
{
    QStringList paths;
    
    
    paths << "/usr/bin/ansible-playbook" << "/usr/local/bin/ansible-playbook";
    paths << "/opt/homebrew/bin/ansible-playbook";
    
    
    auto [isInstalled, programPath] = ProcessManager::commandReachable("ansible-playbook");
    if (isInstalled) {
        paths << programPath.value();
    }
    
    return paths;
}

QString InterpreterManager::runVersionCommand(const QString& interpreter, const QStringList& args)
{
    QProcess process;
    process.start(interpreter, args);
    
    if (!process.waitForFinished(5000)) { 
        return QString();
    }
    
    if (process.exitCode() != 0) {
        return QString();
    }
    
    return QString::fromUtf8(process.readAllStandardOutput()).trimmed();
}
