#ifndef DIRECTCOMMANDEXECUTOR_H
#define DIRECTCOMMANDEXECUTOR_H

#include "../process_executor.h"
#include <QProcess>
#include <QTimer>


class DirectCommandExecutor : public ProcessExecutor
{
    Q_OBJECT

public:
    explicit DirectCommandExecutor(QObject* parent = nullptr, int killTimeout = 3000);
    ~DirectCommandExecutor() override = default;

    
    QString detectInterpreter(const ScriptModel* script) override;
    QStringList buildCommand(const ScriptModel* script) override;
};

#endif 

