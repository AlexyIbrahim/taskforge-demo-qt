#ifndef COMMANDVALIDATOR_H
#define COMMANDVALIDATOR_H

#include <QString>
#include <QStringList>
#include <QSet>
#include <QPair>
#include <QVariantMap>
#include <QRegularExpression>


class CommandValidator
{
public:
    
    static bool isMultiline(const QString& command);
    
    
    static bool hasShebang(const QString& command);
    
    
    static bool looksLikeScriptContent(const QString& command);
    
    
    static QPair<bool, QString> isValidTerminalCommand(const QString& command);
    
    
    static QVariantMap validateForDirectMode(const QString& command);

private:
    
    static const QSet<QString> KNOWN_EXECUTABLES;
    
    
    static bool isExecutableInPath(const QString& executable);
};

#endif 

