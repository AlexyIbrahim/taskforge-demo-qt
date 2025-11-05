#include "tfutils.h"
#include "src/core/app/app.h"
#include "src/core/utils/global.h"
#include "src/models/script_model.h"
#include "src/core/app/main_helper.h"
#include "src/helpers/process/legacy/shell_process.h"
#include "src/helpers/process/executors/process_executor.h"
#include "src/helpers/process/executors/process_executor_factory.h"
#include "src/core/storage/script_storage_manager.h"
#include "src/core/detection/script_language_detector.h"
#include "src/core/detection/interpreter_manager.h"
#include "src/core/execution/parameter_extractor.h"
#include "src/core/execution/command_validator.h"
#include "src/core/execution/launch_command_parser.h"
#include "src/core/events/event_manager.h"
#include "src/helpers/ansi_parser.h"
#include "src/helpers/terminal_widget.h"
#include <QDateTime>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QUuid>
#include <QUrl>
#include <QFileInfo>
#include <QGuiApplication>
#include <QClipboard>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QJsonArray>
#include <QDesktopServices>
#include <QJsonObject>
#include <QJsonDocument>
#include <QMetaObject>
#include <QTimer>
#include <functional>

TFUtils::TFUtils() {
    m_storageManager = new ScriptStorageManager(this);
}

TFUtils::~TFUtils() {
    
    
}

void TFUtils::receiveFilePath(const QString& path)
{
    
    qLog() << "receiveFilePath: " << path;

    TFUtils::addScriptToDB(path);

}

void TFUtils::addScriptToDB(QString scriptPath) {
    StorageService& storageService = Utils::getStorageService();

    
    QFileInfo fileInfo(scriptPath);
    if (!fileInfo.exists()) {
        qWarning() << "Script file does not exist:" << scriptPath;
        return;
    }
    
    if (!fileInfo.isReadable()) {
        qWarning() << "Script file is not readable:" << scriptPath;
        return;
    }

    
    ScriptLanguageDetector detector;
    ScriptLanguageDetector::DetectionResult detectionResult = detector.detectFromFile(scriptPath);
    
    if (!detectionResult.isValid) {
        qWarning() << "Failed to detect language for script:" << scriptPath;
        return;
    }
    
    
    InterpreterManager interpreterManager;
    InterpreterManager::InterpreterInfo interpreterInfo = interpreterManager.detectInterpreter(detectionResult.language);
    
    if (!interpreterInfo.isValid) {
        qWarning() << "No suitable interpreter found for language:" << detectionResult.language;
        
    }

    
    ScriptModel script;
    script.path = scriptPath;
    script.location = static_cast<int>(ScriptLocationEnum::Local);
    script.scriptType = "external";
    script.language = detectionResult.language;
    script.interpreterPath = interpreterInfo.path;
    script.interpreterVersion = interpreterInfo.version;
    
    
    script.alias = fileInfo.baseName();
    
    
    if (script.launchCommand.isEmpty()) {
        if (detectionResult.interpreter.isEmpty()) {
            script.launchCommand = scriptPath;
        } else {
            script.launchCommand = detectionResult.interpreter + " " + scriptPath;
        }
    }

    
    ParameterExtractor extractor;
    QList<ScriptParameter> parameters;
    
    
    QString scriptContent;
    QFile file(scriptPath);
    if (file.exists() && file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        scriptContent = in.readAll();
        file.close();
    }
    if (!scriptContent.isEmpty()) {
        QList<ScriptParameter> contentParams = extractor.extractFromCommand(scriptContent);
        parameters.append(contentParams);
    }
    
    
    QList<ScriptParameter> commandParams = extractor.extractFromCommand(script.launchCommand);
    for (const ScriptParameter& param : commandParams) {
        
        bool exists = false;
        for (const ScriptParameter& existing : parameters) {
            if (existing.name == param.name) {
                exists = true;
                break;
            }
        }
        if (!exists) {
            parameters.append(param);
        }
    }
    
    
    if (!parameters.isEmpty()) {
        QJsonArray paramArray;
        for (const ScriptParameter& param : parameters) {
            QJsonObject paramObj;
            paramObj["name"] = param.name;
            paramObj["display_name"] = param.displayName.isEmpty() ? param.name : param.displayName;
            paramObj["type"] = param.type;
            paramObj["description"] = param.description;
            paramObj["required"] = param.required;
            paramObj["default_value"] = param.defaultValue;
            paramObj["position"] = param.position;
            paramArray.append(paramObj);
        }
        
        QJsonDocument doc(paramArray);
        script.parameters = doc.toJson(QJsonDocument::Compact);
        
        qLog("TFUtils") << "Detected" << parameters.size() << "parameters for script:" << scriptPath;
    }

    storageService.insert(script);

    
    qLog() << "Script added to DB:" << scriptPath << "Language:" << detectionResult.language << "Interpreter:" << interpreterInfo.path;

    
    TFUtils* tfUtils = MainHelper::getContextObjectByName<TFUtils>("tfUtils");
    if (tfUtils) {
        emit tfUtils->scriptAddedToDB(scriptPath);
    }
}

void TFUtils::resetDB() {
    StorageService& storageService = Utils::getStorageService();
    QString dbPath = storageService.getFullDBPath();
    storageService.close();
    Utils::deleteFile(dbPath);

    App& app = Utils::getApp();
    app.storageService = StorageService("db");
    app.initializeDB();
}


QString TFUtils::createInternalScript(const QString& content, const QString& language, const QString& alias) {
    if (content.isEmpty() || language.isEmpty()) {
        qWarning() << "Content and language cannot be empty";
        return QString();
    }
    
    
    QString uuid = QUuid::createUuid().toString(QUuid::WithoutBraces);
    
    
    QString savedUuid = m_storageManager->saveInternalScript(content, language, uuid);
    if (savedUuid.isEmpty()) {
        qWarning() << "Failed to save internal script to storage";
        return QString();
    }
    
    
    ScriptLanguageDetector detector;
    ScriptLanguageDetector::DetectionResult result = detector.detectFromContent(content);
    
    InterpreterManager interpreterManager;
    InterpreterManager::InterpreterInfo interpreterInfo = interpreterManager.detectInterpreter(result.language);
    
    
    ScriptModel script;
    script.path = m_storageManager->getScriptFilePath(uuid, language);
    script.alias = alias.isEmpty() ? "Internal Script" : alias;
    script.language = result.language;
    script.scriptContent = content;
    script.scriptType = "internal";
    script.interpreterPath = interpreterInfo.path;
    script.interpreterVersion = interpreterInfo.version;
    script.location = static_cast<int>(ScriptLocationEnum::InApp);
    
    
    StorageService& storageService = Utils::getStorageService();
    storageService.insert(script);
    
    qLog() << "Created internal script:" << uuid << "Language:" << result.language;
    emit scriptAddedToDB(script.path);
    
    return uuid;
}

bool TFUtils::updateInternalScript(const QString& uuid, const QString& content) {
    if (uuid.isEmpty() || content.isEmpty()) {
        return false;
    }
    
    
    if (!m_storageManager->updateInternalScript(uuid, content)) {
        qWarning() << "Failed to update internal script in storage:" << uuid;
        return false;
    }
    
    
    StorageService& storageService = Utils::getStorageService();
    
    
    qLog() << "Updated internal script:" << uuid;
    return true;
}

bool TFUtils::deleteInternalScript(const QString& uuid) {
    if (uuid.isEmpty()) {
        return false;
    }
    
    
    if (!m_storageManager->deleteInternalScript(uuid)) {
        qWarning() << "Failed to delete internal script from storage:" << uuid;
        return false;
    }
    
    
    StorageService& storageService = Utils::getStorageService();
    
    
    qLog() << "Deleted internal script:" << uuid;
    return true;
}

bool TFUtils::ensureInternalScriptFile(ScriptModel* script) {
    if (!script || script->scriptType != "internal") {
        return false;
    }
    
    if (script->scriptContent.isEmpty()) {
        qWarning() << "Internal script content is empty";
        return false;
    }
    
    
    QString filePath = script->path;
    if (filePath.isEmpty()) {
        
        QString uuid = QUuid::createUuid().toString(QUuid::WithoutBraces);
        filePath = m_storageManager->getScriptFilePath(uuid, script->language);
        script->path = filePath;
    }
    
    
    return m_storageManager->ensureScriptFile(script->path, script->scriptContent, script->language);
}

void TFUtils::runScript(ScriptModel* scriptModel) {
    
    const ScriptModel& script = *scriptModel;
    qLog() << "should run script (legacy sync method)";
    printPretty(scriptModel);

    ShellProcess shell;
    QString localPath = Utils::localFilePath(script.path);
    QString output = shell.runShellScript(localPath);
    qLog() << "output" << output;
    
    
    
}





QVariantMap TFUtils::detectFromLaunchCommand(const QString& command) {
    QVariantMap result;
    
    qLog("TFUtils") << "detectFromLaunchCommand called with command:" << command;
    
    if (command.isEmpty() || command.trimmed().isEmpty()) {
        result["is_valid"] = false;
        result["error"] = "Command is empty";
        result["parameters"] = QVariantList();
        return result;
    }
    
    try {
        ParameterExtractor extractor;
        
        
        QString language = "Unknown";
        QString firstWord = command.split(' ', Qt::SkipEmptyParts).value(0);
        if (firstWord.contains("python")) {
            language = "python";
        } else if (firstWord.contains("bash") || firstWord.contains("sh")) {
            language = "bash";
        } else if (firstWord.contains("node")) {
            language = "javascript";
        } else if (firstWord.contains("ansible")) {
            language = "ansible";
        }
        
        
        QStringList placeholders = extractor.findPlaceholders(command);
        
        qLog("TFUtils") << "  - detected language:" << language;
        qLog("TFUtils") << "  - detected placeholders count:" << placeholders.size();
        
        
        QString interpreterPath = "";
        QString interpreterVersion = "";
        if (language != "Unknown") {
            InterpreterManager interpreterManager;
            auto interpreterInfo = interpreterManager.detectInterpreter(language);
            if (interpreterInfo.isValid) {
                interpreterPath = interpreterInfo.path;
                interpreterVersion = interpreterInfo.version;
            }
        }
        
        
        QVariantList parameters;
        if (!placeholders.isEmpty()) {
            qLog("TFUtils") << "  - extracting parameters from placeholders...";
            QList<ScriptParameter> params = extractor.extractFromCommand(command);
            for (const ScriptParameter& param : params) {
                QVariantMap paramMap;
                paramMap["name"] = param.name;
                paramMap["display_name"] = param.displayName.isEmpty() ? param.name : param.displayName;
                paramMap["type"] = param.type;
                paramMap["description"] = param.description;
                paramMap["required"] = param.required;
                paramMap["default_value"] = param.defaultValue;
                paramMap["position"] = param.position;
                paramMap["is_from_placeholder"] = true;
                parameters.append(paramMap);
                
                qLog("TFUtils") << "    - extracted parameter:" << param.name;
            }
        }
        
        qLog("TFUtils") << "  - total parameters extracted:" << parameters.size();
        
        result["is_valid"] = true;
        result["language"] = language;
        result["interpreter"] = interpreterPath;
        result["interpreter_version"] = interpreterVersion;
        result["file_path"] = "";
        result["parameters"] = parameters;
        result["error"] = "";
        
        return result;
        
    } catch (const std::exception& e) {
        qLog("TFUtils") << "Error in detectFromLaunchCommand:" << e.what();
        result["is_valid"] = false;
        result["error"] = QString("Detection error: %1").arg(e.what());
        result["parameters"] = QVariantList();
        return result;
    } catch (...) {
        qLog("TFUtils") << "Unknown error in detectFromLaunchCommand";
        result["is_valid"] = false;
        result["error"] = "Unknown detection error";
        result["parameters"] = QVariantList();
        return result;
    }
}

QVariantMap TFUtils::validateDirectCommand(const QString& command) {
    return CommandValidator::validateForDirectMode(command);
}

QVariantMap TFUtils::validateCommandRealtime(const QString& command) {
    QVariantMap result;
    
    if (command.isEmpty() || command.trimmed().isEmpty()) {
        result["has_warning"] = false;
        result["warning_message"] = "";
        return result;
    }
    
    
    if (CommandValidator::isMultiline(command)) {
        result["has_warning"] = true;
        result["warning_message"] = "⚠️ Multi-line input detected. This looks like script content, not a command.";
        return result;
    }
    
    
    if (CommandValidator::hasShebang(command)) {
        result["has_warning"] = true;
        result["warning_message"] = "⚠️ Shebang detected. This looks like script content. Use Import or Manual mode instead.";
        return result;
    }
    
    
    if (CommandValidator::looksLikeScriptContent(command)) {
        result["has_warning"] = true;
        result["warning_message"] = "⚠️ This looks like script content rather than a command.";
        return result;
    }
    
    result["has_warning"] = false;
    result["warning_message"] = "";
    return result;
}

QVariantMap TFUtils::validateScriptFilename(const QString& filename) {
    QVariantMap result;
    
    if (filename.isEmpty()) {
        result["is_valid"] = false;
        result["error"] = "Filename cannot be empty";
        return result;
    }
    
    
    QRegularExpression invalidChars(R"([<>:"/\\|?*])");
    if (invalidChars.match(filename).hasMatch()) {
        result["is_valid"] = false;
        result["error"] = "Filename contains invalid characters";
        return result;
    }
    
    QString fullPath = getScriptSavePath(filename);
    QFileInfo fileInfo(fullPath);
    if (fileInfo.exists()) {
        result["is_valid"] = false;
        result["error"] = "File already exists";
        result["existing_path"] = fullPath;
        return result;
    }
    
    result["is_valid"] = true;
    result["save_path"] = fullPath;
    return result;
}

QVariantMap TFUtils::validateImportedFile(const QString& path) {
    QVariantMap result;
    QVariantMap metadata;
    
    try {
        QString localPath = path;
        if (localPath.startsWith("file://")) {
            QUrl url(localPath);
            localPath = url.toLocalFile();
        }
        
        QFileInfo fileInfo(localPath);
        
        
        if (!fileInfo.exists()) {
            result["is_valid"] = false;
            result["metadata"] = metadata;
            result["error"] = QString("File does not exist: %1").arg(localPath);
            return result;
        }
        
        
        if (!fileInfo.isFile()) {
            result["is_valid"] = false;
            result["metadata"] = metadata;
            result["error"] = QString("Path is not a file: %1").arg(localPath);
            return result;
        }
        
        
        ScriptLanguageDetector detector;
        InterpreterManager interpreterMgr;
        
        auto detectionResult = detector.detectFromFile(localPath);
        
        
        metadata["path"] = localPath;
        metadata["language"] = detectionResult.language;
        metadata["interpreter_path"] = detectionResult.interpreter;
        metadata["interpreter_version"] = detectionResult.version.isEmpty() 
            ? "Not detected" 
            : detectionResult.version;
        
        result["is_valid"] = true;
        result["metadata"] = metadata;
        result["error"] = "";
        
        qLog("TFUtils") << "Validated imported file:" << localPath 
                        << "Language:" << detectionResult.language;
        
        return result;
        
    } catch (const std::exception& e) {
        qLog("TFUtils") << "Error validating imported file:" << e.what();
        result["is_valid"] = false;
        result["metadata"] = metadata;
        result["error"] = QString("Validation error: %1").arg(e.what());
        return result;
    } catch (...) {
        qLog("TFUtils") << "Unknown error validating imported file";
        result["is_valid"] = false;
        result["metadata"] = metadata;
        result["error"] = "Unknown validation error";
        return result;
    }
}

QVariantMap TFUtils::validateManualScript(const QString& content) {
    QVariantMap result;
    
    if (content.isEmpty() || content.trimmed().isEmpty()) {
        result["is_valid"] = false;
        result["language"] = "";
        result["error"] = "Script content cannot be empty";
        return result;
    }
    
    
    ScriptLanguageDetector detector;
    auto detectionResult = detector.detectFromContent(content);
    
    if (!detectionResult.isValid || detectionResult.language.isEmpty()) {
        result["is_valid"] = false;
        result["language"] = "Unknown";
        result["error"] = "Could not detect script language";
        return result;
    }
    
    result["is_valid"] = true;
    result["language"] = detectionResult.language;
    result["error"] = "";
    
    return result;
}

QString TFUtils::getScriptContent(const QString& scriptPath) {
    
    QString localPath = scriptPath;
    if (localPath.startsWith("file://")) {
        QUrl url(localPath);
        localPath = url.toLocalFile();
    }
    
    QFile file(localPath);
    if (!file.exists()) {
        qLog("TFUtils") << "File does not exist:" << localPath;
        return "";
    }
    
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qLog("TFUtils") << "Failed to open file:" << localPath;
        return "";
    }
    
    QTextStream in(&file);
    QString content = in.readAll();
    file.close();
    
    return content;
}

bool TFUtils::saveScriptWithMetadata(const QVariantMap& metadata) {
    qLog("TFUtils") << "saveScriptWithMetadata called with metadata keys:" << metadata.keys();
    qLog("TFUtils") << "  - path:" << metadata.value("path").toString();
    qLog("TFUtils") << "  - alias:" << metadata.value("alias").toString();
    qLog("TFUtils") << "  - launch_command:" << metadata.value("launch_command").toString();
    qLog("TFUtils") << "  - script_entry_mode:" << metadata.value("script_entry_mode").toString();
    
    StorageService& storageService = Utils::getStorageService();
    
    QString scriptPath = metadata.value("path").toString();
    if (scriptPath.isEmpty()) {
        qLog("TFUtils") << "ERROR: No path provided in metadata";
        return false;
    }
    
    
    ScriptModel script;
    script.path = scriptPath;
    script.alias = metadata.value("alias").toString();
    script.section = metadata.value("section", "Default").toString();
    script.sectionId = metadata.value("section_id").toString();
    script.language = metadata.value("language").toString();
    script.interpreterPath = metadata.value("interpreter_path").toString();
    script.interpreterVersion = metadata.value("interpreter_version").toString();
    script.scriptType = metadata.value("script_type", "external").toString();
    script.launchCommand = metadata.value("launch_command").toString();
    script.launchMode = metadata.value("launch_mode", "auto").toString();
    script.scriptEntryMode = metadata.value("script_entry_mode", "direct").toString();
    script.parameterStyle = metadata.value("parameter_style").toString();
    script.parameters = metadata.value("parameters").toString();
    script.killTimeout = metadata.value("kill_timeout", 5000).toInt();
    script.originalFilePath = metadata.value("original_file_path").toString();
    script.scriptContent = metadata.value("script_content").toString();
    script.autoOpenOutput = metadata.value("auto_open_output", true).toBool();
    script.eventTriggers = metadata.value("event_triggers").toString();
    script.location = static_cast<int>(ScriptLocationEnum::Local);
    
    
    bool success = storageService.insert(script);
    
    if (success) {
        qLog("TFUtils") << "Script added to DB:" << scriptPath << "Language:" << script.language << "Interpreter:" << script.interpreterPath;
        qLog("TFUtils") << "  - script_entry_mode:" << script.scriptEntryMode << "launch_mode:" << script.launchMode;
        
        
        EventManager::instance().loadTriggersFromDatabase();
        qLog("TFUtils") << "Reloaded event triggers after save";
    } else {
        qLog("TFUtils") << "ERROR: Failed to save script to database:" << scriptPath;
    }
    
    return success;
}

bool TFUtils::updateScriptMetadata(const QVariantMap& metadata) {
    qLog("TFUtils") << "updateScriptMetadata called, metadata keys:" << metadata.keys();
    qLog("TFUtils") << "  - _id:" << metadata.value("_id").toString();
    qLog("TFUtils") << "  - path:" << metadata.value("path").toString();
    qLog("TFUtils") << "  - alias:" << metadata.value("alias").toString();
    qLog("TFUtils") << "  - script_entry_mode:" << metadata.value("script_entry_mode").toString();
    
    
    QString scriptId = metadata.value("_id").toString();
    if (scriptId.isEmpty()) {
        qLog("TFUtils") << "ERROR: No _id provided in metadata for update";
        return false;
    }
    
    
    QStringList setClause;
    QVariantMap bindValues;
    
    
    if (metadata.contains("path")) {
        setClause << "path = :path";
        bindValues[":path"] = metadata.value("path");
    }
    
    
    if (metadata.contains("alias")) {
        setClause << "alias = :alias";
        bindValues[":alias"] = metadata.value("alias");
    }
    if (metadata.contains("section")) {
        setClause << "section = :section";
        bindValues[":section"] = metadata.value("section", "Default");
    }
    if (metadata.contains("section_id")) {
        setClause << "section_id = :section_id";
        bindValues[":section_id"] = metadata.value("section_id");
    }
    if (metadata.contains("language")) {
        setClause << "language = :language";
        bindValues[":language"] = metadata.value("language");
    }
    if (metadata.contains("interpreter_path")) {
        setClause << "interpreter_path = :interpreter_path";
        bindValues[":interpreter_path"] = metadata.value("interpreter_path");
    }
    if (metadata.contains("interpreter_version")) {
        setClause << "interpreter_version = :interpreter_version";
        bindValues[":interpreter_version"] = metadata.value("interpreter_version");
    }
    if (metadata.contains("script_type")) {
        setClause << "script_type = :script_type";
        bindValues[":script_type"] = metadata.value("script_type", "external");
    }
    if (metadata.contains("launch_command")) {
        setClause << "launch_command = :launch_command";
        bindValues[":launch_command"] = metadata.value("launch_command");
    }
    if (metadata.contains("launch_mode")) {
        setClause << "launch_mode = :launch_mode";
        bindValues[":launch_mode"] = metadata.value("launch_mode", "auto");
    }
    if (metadata.contains("script_entry_mode")) {
        setClause << "script_entry_mode = :script_entry_mode";
        bindValues[":script_entry_mode"] = metadata.value("script_entry_mode", "direct");
    }
    if (metadata.contains("parameter_style")) {
        setClause << "parameter_style = :parameter_style";
        bindValues[":parameter_style"] = metadata.value("parameter_style");
    }
    if (metadata.contains("parameters")) {
        setClause << "parameters = :parameters";
        bindValues[":parameters"] = metadata.value("parameters");
    }
    if (metadata.contains("kill_timeout")) {
        setClause << "kill_timeout = :kill_timeout";
        bindValues[":kill_timeout"] = metadata.value("kill_timeout", 5000);
    }
    if (metadata.contains("original_file_path")) {
        setClause << "original_file_path = :original_file_path";
        bindValues[":original_file_path"] = metadata.value("original_file_path");
    }
    if (metadata.contains("script_content")) {
        setClause << "script_content = :script_content";
        bindValues[":script_content"] = metadata.value("script_content");
    }
    if (metadata.contains("auto_open_output")) {
        setClause << "auto_open_output = :auto_open_output";
        bindValues[":auto_open_output"] = metadata.value("auto_open_output", true);
    }
    if (metadata.contains("event_triggers")) {
        setClause << "event_triggers = :event_triggers";
        bindValues[":event_triggers"] = metadata.value("event_triggers");
    }
    
    if (setClause.isEmpty()) {
        qLog("TFUtils") << "No fields to update";
        return false;
    }
    
    
    QString sql = QString("UPDATE %1 SET %2 WHERE _id = :script_id")
                      .arg(ScriptModel::tableName)
                      .arg(setClause.join(", "));
    
    QSqlQuery query(QSqlDatabase::database());
    query.prepare(sql);
    
    
    for (auto it = bindValues.constBegin(); it != bindValues.constEnd(); ++it) {
        query.bindValue(it.key(), it.value());
    }
    query.bindValue(":script_id", scriptId);
    
    bool success = query.exec();
    
    if (success) {
        int rowsAffected = query.numRowsAffected();
        qLog("TFUtils") << "Script updated in DB: _id=" << scriptId << "path=" << metadata.value("path").toString() << "(" << rowsAffected << "rows)";
        qLog("TFUtils") << "  - script_entry_mode:" << metadata.value("script_entry_mode").toString() 
                         << "launch_mode:" << metadata.value("launch_mode").toString();
        
        
        EventManager::instance().loadTriggersFromDatabase();
        qLog("TFUtils") << "Reloaded event triggers after update";
    } else {
        qLog("TFUtils") << "ERROR: Failed to update script in database: _id=" << scriptId;
        qLog("TFUtils") << "SQL Error:" << query.lastError().text();
    }
    
    return success;
}

QVariantMap TFUtils::getScriptById(const QString& scriptId) {
    qLog("TFUtils") << "Fetching script by ID:" << scriptId;
    
    StorageService& storageService = Utils::getStorageService();
    
    
    QVariantMap result = storageService.getById(ScriptModel::tableName, scriptId);
    if (!result.isEmpty() && result.contains("_id")) {
        qLog("TFUtils") << "Found script by _id:" << scriptId << "->" << result.value("alias").toString();
        qLog("TFUtils") << "  toMap() event_triggers:" << result.value("event_triggers");
        return result;
    }
    
    
    QList<ScriptModel*> scripts = storageService.getAll<ScriptModel>();
    
    for (ScriptModel* script : scripts) {
        if (script->path == scriptId || script->alias == scriptId) {
            qLog("TFUtils") << "Found script by path/alias:" << scriptId << "->" << script->alias;
            qLog("TFUtils") << "  eventTriggers member:" << script->eventTriggers;
            QVariantMap result = script->toMap();
            qLog("TFUtils") << "  toMap() event_triggers:" << result.value("event_triggers");
            
            
            qDeleteAll(scripts);
            return result;
        }
    }
    
    
    qDeleteAll(scripts);
    qLog("TFUtils") << "Script not found:" << scriptId;
    return QVariantMap();
}

QString TFUtils::getScriptsDirectory() {
    QString appDataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QString scriptsDir = appDataPath + "/scripts";
    
    
    QDir dir;
    if (!dir.exists(scriptsDir)) {
        dir.mkpath(scriptsDir);
    }
    
    return scriptsDir;
}

QString TFUtils::getScriptSavePath(const QString& filename) {
    QString scriptsDir = getScriptsDirectory();
    QString fullPath = scriptsDir + "/" + filename;
    
    
    QString homePath = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    if (fullPath.startsWith(homePath)) {
        fullPath.replace(0, homePath.length(), "~");
    }
    
    return fullPath;
}

QString TFUtils::generateUniqueFilename(const QString& baseFilename) {
    QString scriptsDir = getScriptsDirectory();
    QString filename = baseFilename;
    QString fullPath = scriptsDir + "/" + filename;
    
    int counter = 1;
    while (QFileInfo::exists(fullPath)) {
        
        int lastDot = baseFilename.lastIndexOf('.');
        QString name = baseFilename.left(lastDot);
        QString extension = baseFilename.mid(lastDot);
        
        filename = QString("%1_%2%3").arg(name).arg(counter).arg(extension);
        fullPath = scriptsDir + "/" + filename;
        counter++;
    }
    
    return filename;
}

QVariantMap TFUtils::saveManualScriptContent(const QString& content, const QString& filename) {
    QVariantMap result;
    
    if (content.isEmpty()) {
        result["success"] = false;
        result["error"] = "Content cannot be empty";
        return result;
    }
    
    if (filename.isEmpty()) {
        result["success"] = false;
        result["error"] = "Filename cannot be empty";
        return result;
    }
    
    
    QString scriptsDir = getScriptsDirectory();
    QString fullPath = scriptsDir + "/" + filename;
    
    
    QFile file(fullPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        result["success"] = false;
        result["error"] = QString("Failed to open file for writing: %1").arg(file.errorString());
        return result;
    }
    
    QTextStream out(&file);
    out << content;
    file.close();
    
    
#ifndef Q_OS_WIN
    file.setPermissions(file.permissions() | QFileDevice::ExeOwner | QFileDevice::ExeGroup | QFileDevice::ExeOther);
#endif
    
    result["success"] = true;
    result["path"] = fullPath;
    result["display_path"] = getScriptSavePath(filename);
    return result;
}

void TFUtils::copyToClipboard(const QString& text) {
    QClipboard* clipboard = QGuiApplication::clipboard();
    if (clipboard) {
        clipboard->setText(text);
        qLog("TFUtils") << "Copied to clipboard:" << text.left(50) << "...";
    } else {
        qLog("TFUtils") << "Failed to access clipboard";
    }
}

QString TFUtils::parseAnsiToHtml(const QString& text) {
    try {
        
        if (!text.contains("\x1b[") && !text.contains("\033[")) {
            return AnsiParser::escapeHtml(text);
        }
        
        
        AnsiParser parser;
        return parser.parseToHtml(text);
        
    } catch (...) {
        
        qLog("TFUtils") << "ANSI parsing failed, falling back to plain text";
        return AnsiParser::stripAnsiCodes(text);
    }
}

void TFUtils::openFolder(const QString& folderPath) {
    QDir dir(folderPath);
    if (!dir.exists()) {
        qWarning() << "Folder does not exist:" << folderPath;
        return;
    }
    
    QUrl url = QUrl::fromLocalFile(folderPath);
    if (!QDesktopServices::openUrl(url)) {
        qWarning() << "Failed to open folder:" << folderPath;
    } else {
        qLog("TFUtils") << "Opened folder:" << folderPath;
    }
}

bool TFUtils::isDatabaseConnected() {
    StorageService& storageService = Utils::getStorageService();
    return storageService.isDbOpen();
}

bool TFUtils::deleteFile(const QString& filePath) {
    QFile file(filePath);
    if (!file.exists()) {
        qLog("TFUtils") << "File does not exist:" << filePath;
        return false;
    }
    
    if (file.remove()) {
        qLog("TFUtils") << "Successfully deleted file:" << filePath;
        return true;
    } else {
        qWarning() << "Failed to delete file:" << filePath;
        return false;
    }
}

void TFUtils::deleteScript(const QString& scriptPath) {
    qLog("TFUtils") << "Deleting script:" << scriptPath;
    
    
    
    
    StorageService& storageService = Utils::getStorageService();
    
    
    QSqlDatabase db = QSqlDatabase::database();
    QSqlQuery query(db);
    query.prepare("SELECT * FROM scripts WHERE path = :path");
    query.bindValue(":path", scriptPath);
    
    if (!query.exec()) {
        qLog("TFUtils") << "Failed to query script:" << query.lastError().text();
        return;
    }
    
    if (!query.next()) {
        qLog("TFUtils") << "Script not found in database:" << scriptPath;
        return;
    }
    
    
    QVariantMap scriptData;
    for (int i = 0; i < query.record().count(); i++) {
        scriptData[query.record().fieldName(i)] = query.value(i);
    }
    
    QString scriptId = scriptData["_id"].toString();
    QString scriptEntryMode = scriptData["script_entry_mode"].toString();
    
    qLog("TFUtils") << "Script data - _id:" << scriptId << "entry_mode:" << scriptEntryMode;
    
    
    QSqlQuery deleteQuery(db);
    deleteQuery.prepare("DELETE FROM scripts WHERE _id = :id");
    deleteQuery.bindValue(":id", scriptId);
    
    bool success = deleteQuery.exec();
    if (!success) {
        qLog("TFUtils") << "Failed to delete script from database:" << deleteQuery.lastError().text();
        return;
    }
    if (success) {
        qLog("TFUtils") << "Successfully deleted script from database:" << scriptPath;
        
        
        if (scriptData["script_entry_mode"].toString() == "manual") {
            QString internalPath = scriptData["path"].toString();
            QFile file(internalPath);
            if (file.exists()) {
                if (file.remove()) {
                    qLog("TFUtils") << "Successfully deleted internal script file:" << internalPath;
                } else {
                    qLog("TFUtils") << "Failed to delete internal script file:" << internalPath;
                }
            }
        }
        
        
        EventManager::instance().loadTriggersFromDatabase();
        qLog("TFUtils") << "Reloaded event triggers after script deletion";
        
        
        qLog("TFUtils") << "Emitting scriptDeleted signal for:" << scriptPath;
        emit scriptDeleted(scriptPath);
        
    } else {
        qLog("TFUtils") << "Failed to delete script from database:" << scriptPath;
    }
}

void TFUtils::clearDatabase() {
    qLog("TFUtils") << "Clearing database...";
    
    
    QString dbPath = App::getInstance().getStorageService().getDBPath();
    qLog("TFUtils") << "Database path:" << dbPath;
    
    
    QSqlDatabase::database().close();
    qLog("TFUtils") << "Database connection closed";
    
    
    if (QFile::exists(dbPath)) {
        if (QFile::remove(dbPath)) {
            qLog("TFUtils") << "✅ Database file deleted:" << dbPath;
        } else {
            qLog("TFUtils") << "⚠️ Failed to delete database file:" << dbPath;
        }
    }
    
    
    QString appDataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    App::getInstance().getStorageService().initializeDB(appDataPath + "/.data", "db");
    qLog("TFUtils") << "Database reopened and initialized";
    
    
    App::getInstance().migrateDB();
    qLog("TFUtils") << "Database migrations complete";
    
    
    EventManager::instance().loadTriggersFromDatabase();
    qLog("TFUtils") << "Event triggers reloaded";
    
    qLog("TFUtils") << "✅ Database cleared and reinitialized";
}

QString TFUtils::getBuildType() const {
    #ifdef BUILD_TYPE
        return QString(BUILD_TYPE);
    #else
        return QString("Unknown");
    #endif
}
