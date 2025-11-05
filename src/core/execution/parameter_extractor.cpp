#include "parameter_extractor.h"
#include "src/core/utils/logger.h"


const QRegularExpression ParameterExtractor::PLACEHOLDER_PATTERN(R"(\$\{(\w+)\})");

ParameterExtractor::ParameterExtractor()
{
}

QList<ScriptParameter> ParameterExtractor::extractFromCommand(const QString& command)
{
    QList<ScriptParameter> parameters;
    
    if (command.isEmpty()) {
        return parameters;
    }
    
    QStringList placeholders = findPlaceholders(command);
    
    
    QStringList uniquePlaceholders;
    for (const QString& placeholder : placeholders) {
        if (!uniquePlaceholders.contains(placeholder)) {
            uniquePlaceholders.append(placeholder);
        }
    }
    
    
    for (int i = 0; i < uniquePlaceholders.size(); ++i) {
        const QString& placeholderName = uniquePlaceholders[i];
        
        QString paramType = detectParameterType(placeholderName);
        
        ScriptParameter param(
            placeholderName,
            paramType,
            QString("Parameter: %1").arg(placeholderName),
            true,  
            QString(),  
            i + 1,  
            placeholderName  
        );
        
        parameters.append(param);
    }
    
    qLog("ParameterExtractor") << "Extracted" << parameters.size() 
                               << "parameters from command:" << command;
    
    return parameters;
}

QStringList ParameterExtractor::findPlaceholders(const QString& command)
{
    QStringList placeholders;
    
    QRegularExpressionMatchIterator it = PLACEHOLDER_PATTERN.globalMatch(command);
    while (it.hasNext()) {
        QRegularExpressionMatch match = it.next();
        QString placeholderName = match.captured(1);
        placeholders.append(placeholderName);
    }
    
    return placeholders;
}

bool ParameterExtractor::hasPlaceholders(const QString& command)
{
    return PLACEHOLDER_PATTERN.match(command).hasMatch();
}

QString ParameterExtractor::injectParameters(const QString& command, const QVariantMap& values)
{
    QString result = command;
    
    
    for (auto it = values.constBegin(); it != values.constEnd(); ++it) {
        QString placeholder = QString("${%1}").arg(it.key());
        QString value = it.value().toString();
        result.replace(placeholder, value);
    }
    
    qLog("ParameterExtractor") << "Injected parameters into command:" << result;
    
    return result;
}

QPair<bool, QStringList> ParameterExtractor::validateAllPlaceholdersProvided(
    const QString& command, const QVariantMap& values)
{
    QStringList placeholders = findPlaceholders(command);
    QStringList missingParams;
    
    
    placeholders.removeDuplicates();
    
    for (const QString& placeholder : placeholders) {
        if (!values.contains(placeholder) || values[placeholder].toString().isEmpty()) {
            missingParams.append(placeholder);
        }
    }
    
    bool isValid = missingParams.isEmpty();
    
    if (!isValid) {
        qLog("ParameterExtractor") << "Missing parameters:" << missingParams;
    }
    
    return qMakePair(isValid, missingParams);
}

QString ParameterExtractor::detectParameterType(const QString& paramName)
{
    QString lowerName = paramName.toLower();
    
    
    if (lowerName.contains("file") || lowerName.contains("path") || 
        lowerName.contains("input") || lowerName.contains("output")) {
        return "file";
    }
    
    if (lowerName.contains("dir") || lowerName.contains("folder") || 
        lowerName.contains("directory")) {
        return "directory";
    }
    
    
    if (lowerName.contains("count") || lowerName.contains("num") || 
        lowerName.contains("port") || lowerName.contains("timeout") ||
        lowerName.contains("size") || lowerName.contains("limit")) {
        return "int";
    }
    
    
    if (lowerName.contains("enable") || lowerName.contains("disable") || 
        lowerName.contains("flag") || lowerName.contains("is_") ||
        lowerName.startsWith("use_") || lowerName.contains("verbose")) {
        return "bool";
    }
    
    
    return "string";
}

