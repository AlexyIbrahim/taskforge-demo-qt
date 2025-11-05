#ifndef NODEJSSCRIPTEXECUTOR_H
#define NODEJSSCRIPTEXECUTOR_H

#include "../process_executor.h"
#include <QProcess>
#include <QTimer>


class NodeJsScriptExecutor : public ProcessExecutor
{
    Q_OBJECT

public:
    explicit NodeJsScriptExecutor(QObject* parent = nullptr, int killTimeout = 3000);
    ~NodeJsScriptExecutor() override = default;

    
    QString detectInterpreter(const ScriptModel* script) override;
    QStringList buildCommand(const ScriptModel* script) override;

private:
    bool checkPackageJson(const QString& scriptPath);
};

#endif 

