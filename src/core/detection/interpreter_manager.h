#ifndef INTERPRETERMANAGER_H
#define INTERPRETERMANAGER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QList>
#include "src/helpers/process/base/process_manager.h"

class InterpreterManager : public QObject
{
    Q_OBJECT

public:
    struct InterpreterInfo {
        QString path;
        QString version;
        bool isValid;
        QString language;
        
        InterpreterInfo() : isValid(false) {}
        InterpreterInfo(const QString& p, const QString& v, bool valid, const QString& lang = QString())
            : path(p), version(v), isValid(valid), language(lang) {}
    };

    explicit InterpreterManager(QObject *parent = nullptr);

    InterpreterInfo detectInterpreter(const QString& language);
    QList<InterpreterInfo> findPythonVersions();
    QList<InterpreterInfo> findShellInterpreters();
    QList<InterpreterInfo> findAnsibleInstallations();
    bool validateInterpreter(const QString& path);
    QString getDefaultInterpreter(const QString& language);
    
    
    QString getInterpreterVersion(const QString& path);
    QString getPythonVersion(const QString& path);
    QString getNodeVersion(const QString& path);
    QString getRubyVersion(const QString& path);

signals:
    void interpreterFound(const QString& language, const InterpreterInfo& info);
    void interpreterValidationFailed(const QString& path, const QString& error);

private:
    InterpreterInfo validateAndGetInfo(const QString& path, const QString& language);
    QStringList getCommonPythonPaths();
    QStringList getCommonShellPaths();
    QStringList getCommonAnsiblePaths();
    QString runVersionCommand(const QString& interpreter, const QStringList& args);
    
    
    QMap<QString, InterpreterInfo> m_cachedInterpreters;
    QMap<QString, QList<InterpreterInfo>> m_cachedVersionLists;
};

#endif 
