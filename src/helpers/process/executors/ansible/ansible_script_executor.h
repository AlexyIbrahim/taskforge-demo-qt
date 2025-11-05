#ifndef ANSIBLESCRIPTEXECUTOR_H
#define ANSIBLESCRIPTEXECUTOR_H

#include "../process_executor.h"
#include <QProcess>
#include <QTimer>
#include <QString>
#include <QStringList>

class AnsibleScriptExecutor : public ProcessExecutor
{
    Q_OBJECT

public:
    explicit AnsibleScriptExecutor(QObject *parent = nullptr);
    ~AnsibleScriptExecutor() override = default;

    
    QString detectInterpreter(const ScriptModel* script) override;
    QStringList buildCommand(const ScriptModel* script) override;

private:
    bool validateAnsiblePlaybook(const ScriptModel* script) const;
    QStringList getAnsibleCommonOptions() const;
};

#endif 
