#ifndef ANSIBLEPROCESS_H
#define ANSIBLEPROCESS_H

#include "src/helpers/process/base/process_manager.h"
#include <QObject>

class AnsibleProcess : public QObject
{
    Q_OBJECT
public:
    explicit AnsibleProcess(QObject *parent = nullptr);

    QString runPlaybook(const QString& playbookPath, const QStringList& params = QStringList()) {
        auto [isInstalled, programPath] = ProcessManager::commandReachable("ansible-playbook");
        if (isInstalled) {
            return runCommand(programPath.value(), QStringList() << playbookPath << params);
        }

        return QString();
    }

    int exitCode() const {
        return processManager.exitCode();
    }

    QString errorOutput() const {
        return processManager.readAllStandardError();
    }
private:
    ProcessManager processManager;

    QString runCommand(const QString& command, const QStringList& params = QStringList()) {
        try {
            processManager.start(command, params);
            processManager.waitForFinished();

            if (processManager.isError()) {
                QString errorOutput = processManager.readAllStandardError();
                qWarning() << "Command failed with exit code" << processManager.exitCode() << ":" << errorOutput;
                return QString();
            } else {
                QString output = processManager.readAllStandardOutput();
                return output;
            }
        } catch (const std::exception& e) {
            qWarning() << "Error running command" << e.what();
            return QString();
        }

        
        
        

        
        

        
        

        
    }
signals:
};

#endif 
