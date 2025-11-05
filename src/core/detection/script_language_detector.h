#ifndef SCRIPTLANGUAGEDETECTOR_H
#define SCRIPTLANGUAGEDETECTOR_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QFileInfo>

class ScriptLanguageDetector : public QObject
{
    Q_OBJECT

public:
    struct DetectionResult {
        QString language;        
        QString interpreter;     
        QString version;         
        bool isValid;
        
        DetectionResult() : isValid(false) {}
        DetectionResult(const QString& lang, const QString& interp, const QString& ver = QString()) 
            : language(lang), interpreter(interp), version(ver), isValid(true) {}
    };

    explicit ScriptLanguageDetector(QObject *parent = nullptr);

    DetectionResult detectFromFile(const QString& path);
    DetectionResult detectFromContent(const QString& content);
    QString parseShebang(const QString& content);
    QStringList getSupportedLanguages();
    
    
    static QString getFileExtension(const QString& path);
    static QString getFirstLine(const QString& content);
    static bool isShebangLine(const QString& line);
    QString extractInterpreterFromShebang(const QString& shebang);
    DetectionResult detectFromExtension(const QString& extension);

private:
    DetectionResult detectFromShebang(const QString& shebang);
    QString detectShellType(const QString& shebang);
    QString detectPythonVersion(const QString& shebang);
    
    
    static const QMap<QString, QString> extensionLanguageMap;
    static const QMap<QString, QString> shebangLanguageMap;
};

#endif 
