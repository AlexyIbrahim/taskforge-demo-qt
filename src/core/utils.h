#ifndef UTILS_H
#define UTILS_H

#include "QtCore/qfileinfo.h"
#include "src/core/config/config.h"
#include <QObject>
#include <QDebug>
#include <QSettings>
#include <QGuiApplication>
#include <QAction>

class App;
class StorageService;

struct ScriptLanguageInfo {
    QString name;
    QString displayName;
    QString extension;
};

enum class ScriptLanguageEnum {
    JavaScript,
    Python,
    Unknown,
};

static const QMap<QString, ScriptLanguageEnum> extensionLanguagesMap = {
    {"js", ScriptLanguageEnum::JavaScript},
    {"py", ScriptLanguageEnum::Python}
};

class Utils : public QObject
{
    Q_OBJECT
public:
    explicit Utils(QObject *parent = nullptr);

    static QGuiApplication& getQApp();
    static App& getApp();
    static StorageService& getStorageService();
    static Config& getConfig();
    
    
    static ScriptLanguageInfo getScriptLanguageInfo(ScriptLanguageEnum language);
    static std::optional<ScriptLanguageInfo> getScriptLanguageByExtension(const QString &extension);
    static QFileInfo getFileInfoFromPath(const QString& path);
    static bool isFile(const QString& path);
    static bool isDir(const QString& path);
    static QString getFilenameFromPath(const QString& path);
    static void deleteFile(const QString &path);
    static bool fileExists(const QString &);
    static bool createAlias(const QString &sourceFilePath, const QString &aliasPath);
    static bool isLocalFile(const QString &filePath);
    static QString localFilePath(const QString &filePath);
private:

signals:
public slots:
};

#endif 
