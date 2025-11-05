#ifndef SHELLSCRIPTEXECUTOR_H
#define SHELLSCRIPTEXECUTOR_H

#include "../process_executor.h"
#include <QProcess>
#include <QTimer>
#include <QString>
#include <QStringList>

class ShellScriptExecutor : public ProcessExecutor
{
    Q_OBJECT

public:
    explicit ShellScriptExecutor(QObject *parent = nullptr);
    ~ShellScriptExecutor() override = default;

    
    QString detectInterpreter(const ScriptModel* script) override;
    QStringList buildCommand(const ScriptModel* script) override;
    
    
    void start(const ScriptModel* script) override;

private:
    bool isExecutableScript(const QString& path);
    void makeScriptExecutable(const QString& path);
};

#endif 
