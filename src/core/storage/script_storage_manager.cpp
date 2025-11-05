#include "script_storage_manager.h"
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QDebug>
#include <QFileInfo>
#include <QStorageInfo>
#include "src/core/utils/logger.h"

ScriptStorageManager::ScriptStorageManager(QObject *parent)
    : QObject{parent}
    , m_scriptsDirectory()  
    , m_databasePath()      
{
    
    
    
}

QString ScriptStorageManager::getScriptsDirectory()
{
    
    if (!m_scriptsDirectory.isEmpty()) {
        return m_scriptsDirectory;
    }
    
    
    QString appDataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    m_scriptsDirectory = appDataPath + "/scripts";
    
    
    QDir dir;
    if (!dir.exists(m_scriptsDirectory)) {
        dir.mkpath(m_scriptsDirectory);
    }
    
    return m_scriptsDirectory;
}

bool ScriptStorageManager::createScriptsDirectory()
{
    
    QString dir = getScriptsDirectory();
    return createDirectoryIfNotExists(dir);
}

bool ScriptStorageManager::setScriptsDirectory(const QString& path)
{
    if (path.isEmpty() || path == m_scriptsDirectory) {
        return false;
    }
    
    QString oldPath = m_scriptsDirectory;
    m_scriptsDirectory = path;
    
    if (!createDirectoryIfNotExists(path)) {
        m_scriptsDirectory = oldPath; 
        return false;
    }
    
    emit directoryChanged(path);
    return true;
}

QString ScriptStorageManager::saveInternalScript(const QString& content, const QString& language, const QString& uuid)
{
    if (content.isEmpty() || language.isEmpty()) {
        emit errorOccurred("Content and language cannot be empty");
        return QString();
    }
    
    QString scriptUuid = uuid.isEmpty() ? QUuid::createUuid().toString(QUuid::WithoutBraces) : uuid;
    QString fileName = generateScriptFileName(language);
    QString filePath = QDir(m_scriptsDirectory).filePath(scriptUuid + "_" + fileName);
    
    if (!writeFileContent(filePath, content)) {
        emit errorOccurred("Failed to save script file: " + filePath);
        return QString();
    }
    
    qLog("ScriptStorageManager") << "Saved internal script:" << filePath;
    emit scriptSaved(scriptUuid, filePath);
    return scriptUuid;
}

bool ScriptStorageManager::deleteInternalScript(const QString& uuid)
{
    if (uuid.isEmpty()) {
        return false;
    }
    
    
    QStringList filters;
    filters << uuid + "_*";
    QDir dir(m_scriptsDirectory);
    QStringList files = dir.entryList(filters, QDir::Files);
    
    bool success = true;
    for (const QString& file : files) {
        QString filePath = dir.absoluteFilePath(file);
        if (!QFile::remove(filePath)) {
            qWarning() << "Failed to delete script file:" << filePath;
            success = false;
        } else {
            qLog("ScriptStorageManager") << "Deleted script file:" << filePath;
        }
    }
    
    if (success) {
        emit scriptDeleted(uuid);
    }
    
    return success;
}

QString ScriptStorageManager::readInternalScript(const QString& uuid)
{
    if (uuid.isEmpty()) {
        return QString();
    }
    
    
    QStringList filters;
    filters << uuid + "_*";
    QDir dir(m_scriptsDirectory);
    QStringList files = dir.entryList(filters, QDir::Files);
    
    if (files.isEmpty()) {
        emit errorOccurred("Script file not found for UUID: " + uuid);
        return QString();
    }
    
    QString filePath = dir.absoluteFilePath(files.first());
    QString content = readFileContent(filePath);
    
    if (content.isEmpty()) {
        emit errorOccurred("Failed to read script content from: " + filePath);
    }
    
    return content;
}

bool ScriptStorageManager::updateInternalScript(const QString& uuid, const QString& content)
{
    if (uuid.isEmpty() || content.isEmpty()) {
        return false;
    }
    
    
    QStringList filters;
    filters << uuid + "_*";
    QDir dir(m_scriptsDirectory);
    QStringList files = dir.entryList(filters, QDir::Files);
    
    if (files.isEmpty()) {
        emit errorOccurred("Script file not found for update: " + uuid);
        return false;
    }
    
    QString filePath = dir.absoluteFilePath(files.first());
    if (!writeFileContent(filePath, content)) {
        emit errorOccurred("Failed to update script file: " + filePath);
        return false;
    }
    
    qLog("ScriptStorageManager") << "Updated internal script:" << filePath;
    return true;
}

bool ScriptStorageManager::validateScriptFile(const QString& path)
{
    QFileInfo fileInfo(path);
    return fileInfo.exists() && fileInfo.isFile() && fileInfo.isReadable();
}

QString ScriptStorageManager::getScriptFilePath(const QString& uuid, const QString& language)
{
    if (uuid.isEmpty()) {
        return QString();
    }
    
    QString fileName = generateScriptFileName(language);
    return QDir(m_scriptsDirectory).filePath(uuid + "_" + fileName);
}

QString ScriptStorageManager::generateScriptFileName(const QString& language)
{
    QString extension = getFileExtension(language);
    return "script." + extension;
}

bool ScriptStorageManager::ensureScriptFile(const QString& uuidOrPath, const QString& content, const QString& language)
{
    QString filePath;
    
    
    if (uuidOrPath.contains('/') || uuidOrPath.contains('\\')) {
        
        filePath = uuidOrPath;
    } else {
        
        filePath = getScriptFilePath(uuidOrPath, language);
    }
    
    
    if (validateScriptFile(filePath)) {
        return true;
    }
    
    
    return writeFileContent(filePath, content);
}

QStringList ScriptStorageManager::listInternalScripts()
{
    QDir dir(m_scriptsDirectory);
    if (!dir.exists()) {
        return QStringList();
    }
    
    QStringList filters;
    filters << "*_script.*";
    return dir.entryList(filters, QDir::Files);
}

bool ScriptStorageManager::cleanupOrphanedFiles()
{
    QDir dir(m_scriptsDirectory);
    if (!dir.exists()) {
        return true;
    }
    
    QStringList files = dir.entryList(QDir::Files);
    int cleanedCount = 0;
    
    for (const QString& file : files) {
        QString filePath = dir.absoluteFilePath(file);
        QFileInfo fileInfo(filePath);
        
        
        if (fileInfo.lastModified().daysTo(QDateTime::currentDateTime()) > 30) {
            
            
            qLog("ScriptStorageManager") << "Potential orphaned file:" << filePath;
        }
    }
    
    return true;
}

qint64 ScriptStorageManager::getDirectorySize()
{
    QDir dir(m_scriptsDirectory);
    if (!dir.exists()) {
        return 0;
    }
    
    qint64 totalSize = 0;
    QStringList files = dir.entryList(QDir::Files);
    
    for (const QString& file : files) {
        QString filePath = dir.absoluteFilePath(file);
        QFileInfo fileInfo(filePath);
        totalSize += fileInfo.size();
    }
    
    return totalSize;
}

QString ScriptStorageManager::getDatabasePath()
{
    
    if (!m_databasePath.isEmpty()) {
        return m_databasePath;
    }
    
    
    QString appDataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    m_databasePath = appDataPath + "/db.sqlite";
    
    return m_databasePath;
}

void ScriptStorageManager::setDatabasePath(const QString& path)
{
    m_databasePath = path;
}

bool ScriptStorageManager::initializeDirectory()
{
    
    QString dir = getScriptsDirectory();
    return createDirectoryIfNotExists(dir);
}

QString ScriptStorageManager::getFileExtension(const QString& language)
{
    if (language == "python") return "py";
    if (language == "bash" || language == "zsh" || language == "fish") return "sh";
    if (language == "ansible") return "yml";
    if (language == "javascript") return "js";
    if (language == "ruby") return "rb";
    if (language == "perl") return "pl";
    if (language == "php") return "php";
    
    return "txt"; 
}

bool ScriptStorageManager::writeFileContent(const QString& path, const QString& content)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }
    
    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << content;
    file.close();
    
    return true;
}

QString ScriptStorageManager::readFileContent(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QString();
    }
    
    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    QString content = in.readAll();
    file.close();
    
    return content;
}

bool ScriptStorageManager::createDirectoryIfNotExists(const QString& path)
{
    QDir dir;
    if (!dir.exists(path)) {
        if (!dir.mkpath(path)) {
            emit errorOccurred("Failed to create directory: " + path);
            return false;
        }
        qLog("ScriptStorageManager") << "Created directory:" << path;
    }
    return true;
}
