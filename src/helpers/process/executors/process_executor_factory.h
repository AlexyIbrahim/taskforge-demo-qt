#ifndef PROCESSEXECUTORFACTORY_H
#define PROCESSEXECUTORFACTORY_H

#include <QObject>
#include <QString>

class ProcessExecutor;
class ScriptModel;

class ProcessExecutorFactory : public QObject
{
    Q_OBJECT

public:
    explicit ProcessExecutorFactory(QObject *parent = nullptr);

    
    static ProcessExecutor* createExecutor(const ScriptModel* script);
    
    
    static QString detectScriptLanguage(const ScriptModel* script);
    static bool isInternalScript(const ScriptModel* script);
    static bool isExternalScript(const ScriptModel* script);
    
    
    static bool validateScriptForExecution(const ScriptModel* script);
    static QString getValidationError(const ScriptModel* script);

signals:
    void executorCreated(const QString& language, ProcessExecutor* executor);
    void creationFailed(const QString& error);

private:
    static ProcessExecutor* createShellExecutor(QObject* parent);
    static ProcessExecutor* createPythonExecutor(QObject* parent);
    static ProcessExecutor* createAnsibleExecutor(QObject* parent);
    static ProcessExecutor* createDirectExecutor(QObject* parent);
    static ProcessExecutor* createNodeJsExecutor(QObject* parent);
    static ProcessExecutor* createGenericExecutor(QObject* parent);
};

#endif 
