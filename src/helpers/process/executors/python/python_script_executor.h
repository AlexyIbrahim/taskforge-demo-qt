#ifndef PYTHONSCRIPTEXECUTOR_H
#define PYTHONSCRIPTEXECUTOR_H

#include "../process_executor.h"
#include <QProcess>
#include <QTimer>
#include <QString>
#include <QStringList>

class PythonScriptExecutor : public ProcessExecutor
{
    Q_OBJECT

public:
    explicit PythonScriptExecutor(QObject *parent = nullptr);
    ~PythonScriptExecutor() override = default;

    
    QString detectInterpreter(const ScriptModel* script) override;
    QStringList buildCommand(const ScriptModel* script) override;

private:
    bool validatePythonScript(const ScriptModel* script) const;
};

#endif 
