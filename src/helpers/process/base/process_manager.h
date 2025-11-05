#ifndef PROCESSMANAGER_H
#define PROCESSMANAGER_H

#include "src/core/utils/exception.h"
#include "src/core/utils/logger.h"
#include <QProcess>
#include <QObject>
#include <QString>
#include <future>
#include <QStringList>

#include <QDebug>
#include <QtConcurrent/QtConcurrent>

class ProcessManager : public QObject
{
    Q_OBJECT
public:
    
    explicit ProcessManager(QObject *parent = nullptr);

    QFuture<void> startAndWaitForFinished(const QString &program, const QStringList &arguments)
    {
        QFuture<void> future = QtConcurrent::run([this, program, arguments]() {
            std::unique_ptr<QProcess> process(new QProcess);
            
            copySettings(m_process, process.get());

            this->m_process = process.get();

            try {
                this->start(program, arguments);
                this->waitForFinished();

                if (this->isSuccess()) {
                    return;
                } else {
                    throw std::runtime_error("Operation failed");
                }
            } catch (...) {
                emit errorOccurred(process->error());
                throw std::current_exception();
            }
        });

        return future;
    }

    QFuture<void> startAndWaitForFinished(const QString& scriptWithParams) {
        auto [program, commandList] = parseCommandAndArguments(scriptWithParams);
        return startAndWaitForFinished(program, commandList);
    }

    
    
    
    

    
    
    
    

    

    
    
    
    
    

    
    
    
    
    
    
    
    
    
    
    
    
    
    
    

    
    
    
    
    
    
    
    
    
    

    
    

    
    

    QFuture<QString> startAndWaitForStrResponse(const QString &program, const QStringList &arguments)
    {
        
        
        QFuture<QString> future = QtConcurrent::run([this, program, arguments]() {

            QString output;
            std::unique_ptr<QProcess> process(new QProcess);
            
            copySettings(m_process, process.get());

            this->m_process = process.get(); 

            
            try {
                this->start(program, arguments);

                this->waitForFinished();
                if (this->isSuccess()) {
                    if (process->state() == QProcess::NotRunning) {
                        output = process->readAllStandardOutput();
                        
                        
                        
                        return output;
                    } else {
                        emit errorOccurred(process->error());
                        throw std::runtime_error("No output");
                    }
                } else {
                    emit errorOccurred(process->error());
                    throw std::runtime_error("Operation failed");
                }
            } catch (...) {
                QString errorStr = process->readAllStandardError();
                qLog("ProcessManager - startAndWaitForStrResponse") << "Error occurred while executing" << errorStr;
                
                emit errorOccurred(process->error());

                
                
                throw std::runtime_error(errorStr.toStdString());
                
            }

            
        });

        return future;
    }

    QFuture<QString> startAndWaitForStrResponse(const QString& scriptWithParams) {
        auto [program, commandList] = parseCommandAndArguments(scriptWithParams);
        return startAndWaitForStrResponse(program, commandList);
    }

    
    QFuture<QStringList> startAndWaitForLinesResponse(const QString &program, const QStringList &arguments) {
        return QtConcurrent::run([this, program, arguments]() {
            try {
                QFuture<QString> future = startAndWaitForStrResponse(program, arguments);
                future.waitForFinished();
                QString output = future.result();
                QStringList lines = output.split('\n'); 
                if (lines.isEmpty()) {
                    throw std::runtime_error("Operation failed");
                } else if (lines.size() > 0 && lines.last().isEmpty()) {
                    lines.removeLast();
                }
                return lines;
            } catch (const std::exception& e) {
                qLog("ProcessManager - startAndWaitForLinesResponse") << "Error occurred while executing" << e.what();

                throw std::current_exception();
            }
        });
    }

    QFuture<QStringList> startAndWaitForLinesResponse(const QString& scriptWithParams) {
        auto [program, commandList] = parseCommandAndArguments(scriptWithParams);
        return startAndWaitForLinesResponse(program, commandList);
    }

    static std::optional<QString> execute(const QString &program, const QStringList &arguments) {
        ProcessManager processManager;
        processManager.start(program, arguments);
        processManager.waitForFinished();

        if (processManager.isError()) {
            return std::nullopt;
        } else {
            return processManager.readAllStandardOutput().trimmed();
        }
    }

    static std::pair<bool, std::optional<QString>> commandReachable(const QString &command) {
        std::optional<QString> programPath = ProcessManager::execute("which", QStringList() << command);
        if (programPath.has_value()) {
            return std::make_pair(true, programPath);
        }
        return std::make_pair(false, programPath);
    }

    void start(const QString &program, const QStringList &arguments) {
        if (program == "which") {
            qLog("ProcessManager") << "Executing" << program << arguments.join(" ");

            emit willStart();
            m_process->start(program, arguments);
            emit didStart();
        } else {
            
            QString trimmedProgram = program.trimmed();

            QFileInfo fileInfo(trimmedProgram);
            if (fileInfo.exists() && fileInfo.isFile() && fileInfo.isExecutable() && fileInfo.isNativePath()) {
                qLog("ProcessManager") << "Executing" << trimmedProgram << arguments.join(" ");
                emit willStart();
                m_process->start(trimmedProgram, arguments);
                emit didStart();
            } else {
                auto [isInstalled, programPath] = commandReachable(trimmedProgram);
                if (isInstalled) {
                    QString trimmedProgramPath = programPath.value().trimmed();
                    qLog("ProcessManager") << "programPath:" << trimmedProgramPath;

                    qLog("ProcessManager") << "Executing" << trimmedProgramPath << arguments.join(" ");
                    emit willStart();
                    m_process->start(trimmedProgramPath, arguments);
                    emit didStart();
                }
            }

        }
    }

    void start(const QString& scriptWithParams) {
        qLog("ProcessManager") << "Executing" << scriptWithParams;
        auto [program, commandList] = parseCommandAndArguments(scriptWithParams);

        this->start(program, commandList);

        
        
        
    }

    std::pair<QString, QStringList> parseCommandAndArguments(const QString& scriptWithParams)
    {
        
        QStringList commandList;
        QString currentArgument;
        bool insideQuotes = false;

        for (const QChar& c : scriptWithParams) {
            if (c == '\"') {
                insideQuotes = !insideQuotes;
            } else if (c == ' ' && !insideQuotes) {
                if (!currentArgument.isEmpty()) {
                    commandList.append(currentArgument);
                    currentArgument.clear();
                }
            } else {
                currentArgument.append(c);
            }
        }

        if (!currentArgument.isEmpty()) {
            commandList.append(currentArgument);
        }

        QString program = commandList.first();
        commandList.removeFirst();

        QString commandListStr = commandList.join(", ");
        qLog() << "parsing command, program:" << program << ", commandList:" << commandListStr;

        return { program, commandList };
    }

    void setWorkingDirectory(const QString &dir)
    {
        m_process->setWorkingDirectory(dir);
    }

    QString workingDirectory() const
    {
        return m_process->workingDirectory();
    }

    void waitForFinished(int msecs = -1)
    {
        m_process->waitForFinished(msecs);
        emit finished(this->exitCode(), this->exitStatus());
    }

    QString readAllStandardOutput()
    {
        return m_process->readAllStandardOutput();
    }

    QString readAllStandardError() const
    {
        return m_process->readAllStandardError();
    }

    QProcess::ProcessState state() const
    {
        return m_process->state();
    }

    int exitCode() const
    {
        return m_process->exitCode();
    }

    QProcess::ExitStatus exitStatus() const
    {
        return m_process->exitStatus();
    }

    QStringList getEnvironment() const
    {
        return m_process->environment();
    }

    bool isError() {
        if ((m_process->exitStatus() == QProcess::NormalExit) && (m_process->exitCode() == 0)) {
            return false;
        } else {
            return true;
        }
    }

    bool isSuccess() {
        return !isError();
    }

    void terminate()
    {
        m_process->terminate();
    }

    void kill()
    {
        m_process->kill();
    }

signals:
    void willStart();
    void didStart();
    void finished(int exitCode, QProcess::ExitStatus exitStatus);
    void errorOccurred(QProcess::ProcessError error);

private:
    QProcess *m_process;

    void copySettings(QProcess *from, QProcess *to)
    {
        to->setWorkingDirectory(from->workingDirectory());
        to->setEnvironment(from->environment());
        to->setProcessEnvironment(from->processEnvironment());
        to->setProgram(from->program());
        to->setArguments(from->arguments());
    }
};

#endif 
