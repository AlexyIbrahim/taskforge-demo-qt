#ifndef LAUNCHCOMMANDPARSER_H
#define LAUNCHCOMMANDPARSER_H

#include <QObject>
#include <QString>
#include <QStringList>

class LaunchCommandParser : public QObject
{
    Q_OBJECT

public:
    struct ParsedCommand {
        QString interpreter;     
        QString scriptPath;     
        QStringList arguments;  
        bool isValid;
        
        ParsedCommand() : isValid(false) {}
        ParsedCommand(const QString& interp, const QString& path, const QStringList& args)
            : interpreter(interp), scriptPath(path), arguments(args), isValid(true) {}
    };

    explicit LaunchCommandParser(QObject *parent = nullptr);

    
    ParsedCommand parse(const QString& launchCommand, const QString& scriptPath = QString());
    
    
    static bool isAbsolutePath(const QString& path);
    static bool isRelativePath(const QString& path);
    static bool isExecutablePath(const QString& path);
    static QStringList splitCommandLine(const QString& command);
    static QString joinCommandLine(const QStringList& parts);
    
    
    bool validateParsedCommand(const ParsedCommand& parsed) const;
    QString getValidationError(const ParsedCommand& parsed) const;

signals:
    void commandParsed(const QString& originalCommand, const ParsedCommand& parsed);
    void parsingFailed(const QString& command, const QString& error);

private:
    ParsedCommand parseFullCommand(const QString& command);
    ParsedCommand parsePartialCommand(const QString& command, const QString& scriptPath);
    QString extractInterpreter(const QString& command);
    QString extractScriptPath(const QString& command, const QString& fallbackPath);
    QStringList extractArguments(const QString& command);
    bool isInterpreterCommand(const QString& command);
    QString normalizePath(const QString& path);
};

#endif 
