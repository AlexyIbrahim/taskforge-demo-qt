#include "script_language_detector.h"
#include <QFile>
#include <QTextStream>
#include <QDebug>
#include <QRegularExpression>


const QMap<QString, QString> ScriptLanguageDetector::extensionLanguageMap = {
    {"sh", "bash"},
    {"bash", "bash"},
    {"zsh", "zsh"},
    {"fish", "fish"},
    {"py", "python"},
    {"py3", "python"},
    {"yml", "ansible"},
    {"yaml", "ansible"},
    {"js", "javascript"},
    {"rb", "ruby"},
    {"pl", "perl"},
    {"php", "php"}
};

const QMap<QString, QString> ScriptLanguageDetector::shebangLanguageMap = {
    {"bash", "bash"},
    {"sh", "bash"},
    {"zsh", "zsh"},
    {"fish", "fish"},
    {"python", "python"},
    {"python3", "python"},
    {"python2", "python"},
    {"node", "javascript"},
    {"ruby", "ruby"},
    {"perl", "perl"},
    {"php", "php"},
    {"ansible-playbook", "ansible"}
};

ScriptLanguageDetector::ScriptLanguageDetector(QObject *parent)
    : QObject{parent}
{
}

ScriptLanguageDetector::DetectionResult ScriptLanguageDetector::detectFromFile(const QString& path)
{
    QFileInfo fileInfo(path);
    if (!fileInfo.exists() || !fileInfo.isFile()) {
        return DetectionResult();
    }

    
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        
        return detectFromExtension(fileInfo.suffix());
    }

    QTextStream in(&file);
    QString firstLine = in.readLine();
    file.close();

    if (isShebangLine(firstLine)) {
        return detectFromShebang(firstLine);
    }

    
    return detectFromExtension(fileInfo.suffix());
}

ScriptLanguageDetector::DetectionResult ScriptLanguageDetector::detectFromContent(const QString& content)
{
    QString firstLine = getFirstLine(content);
    
    if (isShebangLine(firstLine)) {
        return detectFromShebang(firstLine);
    }

    
    
    return DetectionResult();
}

QString ScriptLanguageDetector::parseShebang(const QString& content)
{
    QString firstLine = getFirstLine(content);
    if (isShebangLine(firstLine)) {
        return firstLine;
    }
    return QString();
}

QStringList ScriptLanguageDetector::getSupportedLanguages()
{
    return {"bash", "zsh", "fish", "python", "ansible", "javascript", "ruby", "perl", "php"};
}

QString ScriptLanguageDetector::getFileExtension(const QString& path)
{
    QFileInfo fileInfo(path);
    return fileInfo.suffix().toLower();
}

QString ScriptLanguageDetector::getFirstLine(const QString& content)
{
    QStringList lines = content.split('\n');
    return lines.isEmpty() ? QString() : lines.first().trimmed();
}

bool ScriptLanguageDetector::isShebangLine(const QString& line)
{
    return line.startsWith("#!");
}

ScriptLanguageDetector::DetectionResult ScriptLanguageDetector::detectFromExtension(const QString& extension)
{
    QString lang = extensionLanguageMap.value(extension.toLower());
    if (lang.isEmpty()) {
        return DetectionResult();
    }

    
    QString interpreter;
    if (lang == "bash" || lang == "zsh" || lang == "fish") {
        interpreter = lang;
    } else if (lang == "python") {
        interpreter = "python3";
    } else if (lang == "ansible") {
        interpreter = "ansible-playbook";
    } else if (lang == "javascript") {
        interpreter = "node";
    } else if (lang == "ruby") {
        interpreter = "ruby";
    } else if (lang == "perl") {
        interpreter = "perl";
    } else if (lang == "php") {
        interpreter = "php";
    }

    return DetectionResult(lang, interpreter);
}

ScriptLanguageDetector::DetectionResult ScriptLanguageDetector::detectFromShebang(const QString& shebang)
{
    QString interpreter = extractInterpreterFromShebang(shebang);
    if (interpreter.isEmpty()) {
        return DetectionResult();
    }

    QString language = shebangLanguageMap.value(interpreter);
    if (language.isEmpty()) {
        return DetectionResult();
    }

    QString version;
    if (language == "python") {
        version = detectPythonVersion(shebang);
    }

    return DetectionResult(language, interpreter, version);
}

QString ScriptLanguageDetector::extractInterpreterFromShebang(const QString& shebang)
{
    
    QString content = shebang.mid(2).trimmed();
    
    
    if (content.startsWith("/usr/bin/env ")) {
        return content.mid(13).split(' ').first();
    }
    
    
    QStringList parts = content.split(' ');
    if (!parts.isEmpty()) {
        QString path = parts.first();
        QFileInfo fileInfo(path);
        return fileInfo.fileName();
    }
    
    return QString();
}

QString ScriptLanguageDetector::detectShellType(const QString& shebang)
{
    QString interpreter = extractInterpreterFromShebang(shebang);
    return shebangLanguageMap.value(interpreter, "bash");
}

QString ScriptLanguageDetector::detectPythonVersion(const QString& shebang)
{
    QString interpreter = extractInterpreterFromShebang(shebang);
    
    
    QRegularExpression versionRegex(R"(python(\d+\.?\d*))");
    QRegularExpressionMatch match = versionRegex.match(interpreter);
    
    if (match.hasMatch()) {
        return match.captured(1);
    }
    
    
    if (interpreter == "python3") {
        return "3";
    }
    
    return QString();
}
