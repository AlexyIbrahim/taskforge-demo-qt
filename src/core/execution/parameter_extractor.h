#ifndef PARAMETEREXTRACTOR_H
#define PARAMETEREXTRACTOR_H

#include <QString>
#include <QStringList>
#include <QList>
#include <QVariantMap>
#include <QRegularExpression>
#include "src/models/script_parameter.h"


class ParameterExtractor
{
public:
    ParameterExtractor();
    
    
    QList<ScriptParameter> extractFromCommand(const QString& command);
    
    
    QStringList findPlaceholders(const QString& command);
    
    
    bool hasPlaceholders(const QString& command);
    
    
    QString injectParameters(const QString& command, const QVariantMap& values);
    
    
    QPair<bool, QStringList> validateAllPlaceholdersProvided(
        const QString& command, const QVariantMap& values);

private:
    
    static const QRegularExpression PLACEHOLDER_PATTERN;
    
    
    QString detectParameterType(const QString& paramName);
};

#endif 

