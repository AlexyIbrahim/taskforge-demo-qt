#ifndef TFUTILS_H
#define TFUTILS_H

#include <QObject>
#include <QString>
#include <QMap>
#include <QVariantMap>
#include <QClipboard>

class ScriptModel;
class ShellProcess;
class ProcessExecutor;
class ScriptStorageManager;

enum class ScriptLocationEnum {
    Local = 1,
    Remote,
    InApp,
};

const QMap<ScriptLocationEnum, QString> scriptLocationDescription = {
    {ScriptLocationEnum::Local, "Local"},
    {ScriptLocationEnum::Remote, "Remote"},
    {ScriptLocationEnum::InApp, "InApp"},
};

class TFUtils: public QObject
{
    Q_OBJECT
public:
    TFUtils();
    ~TFUtils();

    Q_INVOKABLE void receiveFilePath(const QString& path);
    static void addScriptToDB(QString scriptPath);
    Q_INVOKABLE static void resetDB();
    
    
    Q_INVOKABLE QString createInternalScript(const QString& content, const QString& language, const QString& alias);
    Q_INVOKABLE bool updateInternalScript(const QString& uuid, const QString& content);
    Q_INVOKABLE bool deleteInternalScript(const QString& uuid);
    
    
    Q_INVOKABLE bool saveScriptWithMetadata(const QVariantMap& metadata);
    Q_INVOKABLE bool updateScriptMetadata(const QVariantMap& metadata);
    Q_INVOKABLE QVariantMap getScriptById(const QString& scriptId);
    
    
    Q_INVOKABLE QVariantMap detectFromLaunchCommand(const QString& command);
    Q_INVOKABLE QVariantMap validateDirectCommand(const QString& command);
    Q_INVOKABLE QVariantMap validateCommandRealtime(const QString& command);
    Q_INVOKABLE QVariantMap validateScriptFilename(const QString& filename);
    Q_INVOKABLE QVariantMap validateImportedFile(const QString& path);
    Q_INVOKABLE QVariantMap validateManualScript(const QString& content);
    Q_INVOKABLE QString getScriptContent(const QString& scriptPath);
    
    
    Q_INVOKABLE QString getScriptsDirectory();
    Q_INVOKABLE QString getScriptSavePath(const QString& filename);
    Q_INVOKABLE QString generateUniqueFilename(const QString& baseFilename);
    Q_INVOKABLE QVariantMap saveManualScriptContent(const QString& content, const QString& filename);
    
    
    Q_INVOKABLE void copyToClipboard(const QString& text);
    Q_INVOKABLE QString parseAnsiToHtml(const QString& text);
    Q_INVOKABLE void openFolder(const QString& folderPath);
    Q_INVOKABLE bool isDatabaseConnected();
    Q_INVOKABLE bool deleteFile(const QString& filePath);
    Q_INVOKABLE QString getBuildType() const;
    
    
    Q_INVOKABLE void deleteScript(const QString& scriptPath);
    Q_INVOKABLE void clearDatabase();
    
    
    Q_INVOKABLE void runScript(ScriptModel* scriptModel);

private:
    ScriptStorageManager* m_storageManager;
    bool ensureInternalScriptFile(ScriptModel* script);

signals:
    void scriptAddedToDB(const QString& scriptPath);
    void scriptDeleted(const QString& scriptPath);
    void scriptUpdated(const QString& scriptPath);
};

#endif 
