#ifndef SCRIPTSTORAGEMANAGER_H
#define SCRIPTSTORAGEMANAGER_H

#include <QObject>
#include <QString>
#include <QDir>
#include <QUuid>
#include <QFileInfo>

class ScriptStorageManager : public QObject
{
    Q_OBJECT

public:
    explicit ScriptStorageManager(QObject *parent = nullptr);

    
    Q_INVOKABLE QString getScriptsDirectory();
    Q_INVOKABLE bool createScriptsDirectory();
    Q_INVOKABLE bool setScriptsDirectory(const QString& path);
    
    
    QString saveInternalScript(const QString& content, const QString& language, const QString& uuid = QString());
    bool deleteInternalScript(const QString& uuid);
    QString readInternalScript(const QString& uuid);
    bool updateInternalScript(const QString& uuid, const QString& content);
    
    
    bool validateScriptFile(const QString& path);
    QString getScriptFilePath(const QString& uuid, const QString& language);
    QString generateScriptFileName(const QString& language);
    bool ensureScriptFile(const QString& uuid, const QString& content, const QString& language);
    
    
    Q_INVOKABLE QStringList listInternalScripts();
    Q_INVOKABLE bool cleanupOrphanedFiles();
    Q_INVOKABLE qint64 getDirectorySize();
    
    
    Q_INVOKABLE QString getDatabasePath();
    Q_INVOKABLE void setDatabasePath(const QString& path);

signals:
    void scriptSaved(const QString& uuid, const QString& filePath);
    void scriptDeleted(const QString& uuid);
    void directoryChanged(const QString& newPath);
    void errorOccurred(const QString& error);

private:
    QString m_scriptsDirectory;
    QString m_databasePath;
    
    bool initializeDirectory();
    QString getFileExtension(const QString& language);
    bool writeFileContent(const QString& path, const QString& content);
    QString readFileContent(const QString& path);
    bool createDirectoryIfNotExists(const QString& path);
};

#endif 
