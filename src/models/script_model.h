#ifndef SCRIPTMODEL_H
#define SCRIPTMODEL_H

#include "src/core/database/base_model.h"
#include "src/core/utils/tfutils.h"
#include <QString>
#include <QJsonDocument>
#include <QJsonArray>
#include <QVariantList>

class ScriptModel: public BaseModel
{
    Q_OBJECT

    
    Q_PROPERTY(QString _id READ getId WRITE setId NOTIFY idChanged)

    
    Q_PROPERTY(QString path MEMBER path)
    Q_PROPERTY(QString alias MEMBER alias)
    Q_PROPERTY(QString language MEMBER language)
    Q_PROPERTY(QString launchCommand MEMBER launchCommand)
    Q_PROPERTY(QString image MEMBER image)
    Q_PROPERTY(int location MEMBER location)
    Q_PROPERTY(QString lastRunTime MEMBER lastRunTime NOTIFY lastRunTimeChanged)
    
    
    Q_PROPERTY(QString scriptContent MEMBER scriptContent NOTIFY scriptContentChanged)
    Q_PROPERTY(QString interpreterPath MEMBER interpreterPath NOTIFY interpreterPathChanged)
    Q_PROPERTY(QString interpreterVersion MEMBER interpreterVersion NOTIFY interpreterVersionChanged)
    Q_PROPERTY(QString scriptType MEMBER scriptType NOTIFY scriptTypeChanged)
    Q_PROPERTY(QString parameters MEMBER parameters NOTIFY parametersChanged)
    
    
    Q_PROPERTY(QString parameterStyle MEMBER parameterStyle NOTIFY parameterStyleChanged)
    Q_PROPERTY(int killTimeout MEMBER killTimeout NOTIFY killTimeoutChanged)
    Q_PROPERTY(QString launchMode MEMBER launchMode NOTIFY launchModeChanged)
    Q_PROPERTY(QString scriptEntryMode MEMBER scriptEntryMode NOTIFY scriptEntryModeChanged)
    Q_PROPERTY(QString originalFilePath MEMBER originalFilePath NOTIFY originalFilePathChanged)
    Q_PROPERTY(QString scriptSlug MEMBER scriptSlug NOTIFY scriptSlugChanged)
    Q_PROPERTY(QString marketplaceId MEMBER marketplaceId NOTIFY marketplaceIdChanged)
    Q_PROPERTY(bool isLocked MEMBER isLocked NOTIFY isLockedChanged)
    Q_PROPERTY(bool isPublic MEMBER isPublic NOTIFY isPublicChanged)
    Q_PROPERTY(bool autoOpenOutput MEMBER autoOpenOutput NOTIFY autoOpenOutputChanged)
    Q_PROPERTY(QString section MEMBER section NOTIFY sectionChanged)
    Q_PROPERTY(QString sectionId MEMBER sectionId NOTIFY sectionIdChanged)
    Q_PROPERTY(bool isRunning MEMBER isRunning NOTIFY isRunningChanged)
    Q_PROPERTY(QString eventTriggers MEMBER eventTriggers NOTIFY eventTriggersChanged)

private:

public:
    ScriptModel();

    static inline const QString tableName = "scripts";

    QString path;
    QString alias; 
    QString language; 
    QString launchCommand; 
    QString image; 
    int location; 
    QString lastRunTime; 
    
    
    QString scriptContent;        
    QString interpreterPath;      
    QString interpreterVersion; 
    QString scriptType;           
    QString parameters;           
    
    
    QString parameterStyle;       
    int killTimeout = 5000;       
    QString launchMode = "auto";  
    QString scriptEntryMode = "direct"; 
    QString originalFilePath;     
    QString scriptSlug;           
    QString marketplaceId;        
    bool isLocked = false;        
    bool isPublic = true;         
    bool autoOpenOutput = true;   
    QString section = "Default";  
    QString sectionId = "";       
    bool isRunning = false;       
    QString eventTriggers;        

    
    QString getId() const { return _id; }
    void setId(const QString& id) { _id = id; emit idChanged(); }

    
    Q_INVOKABLE bool hasParameters() const {
        return !parameters.isEmpty() && parameters != "[]" && parameters != "null";
    }
    
    Q_INVOKABLE QVariantList getParameterDefinitions() const {
        
        if (parameters.isEmpty() || parameters == "[]" || parameters == "null") {
            return QVariantList();
        }
        
        
        QJsonDocument doc = QJsonDocument::fromJson(parameters.toUtf8());
        if (doc.isArray()) {
            return doc.array().toVariantList();
        }
        return QVariantList();
    }
    
    Q_INVOKABLE bool hasTriggers() const {
        return !eventTriggers.isEmpty() && eventTriggers != "[]" && eventTriggers != "null";
    }
    
    Q_INVOKABLE QVariantList getTriggerDefinitions() const {
        
        if (eventTriggers.isEmpty() || eventTriggers == "[]" || eventTriggers == "null") {
            return QVariantList();
        }
        
        
        QJsonDocument doc = QJsonDocument::fromJson(eventTriggers.toUtf8());
        if (doc.isArray()) {
            return doc.array().toVariantList();
        }
        return QVariantList();
    }
    
    virtual QList<Definition> getDefinitions() const {
        QList<Definition> definitions = BaseModel::getDefinitions();
        definitions.append(Definition{"id", "INTEGER", "id"});
        definitions.append(Definition{"path", "TEXT", "path"});
        definitions.append(Definition{"alias", "TEXT", "alias"});
        definitions.append(Definition{"language", "TEXT", "language"});
        definitions.append(Definition{"launch_command", "TEXT", "launchCommand"});
        definitions.append(Definition{"image", "TEXT", "image"});
        definitions.append(Definition{"location", "INTEGER", "location"});
        definitions.append(Definition{"last_run_time", "TEXT", "lastRunTime"});
        
        
        definitions.append(Definition{"script_content", "TEXT", "scriptContent"});
        definitions.append(Definition{"interpreter_path", "TEXT", "interpreterPath"});
        definitions.append(Definition{"interpreter_version", "TEXT", "interpreterVersion"});
        definitions.append(Definition{"script_type", "TEXT", "scriptType"});
        definitions.append(Definition{"parameters", "TEXT", "parameters"});
        
        
        definitions.append(Definition{"parameter_style", "TEXT", "parameterStyle"});
        definitions.append(Definition{"kill_timeout", "INTEGER", "killTimeout"});
        definitions.append(Definition{"launch_mode", "TEXT", "launchMode"});
        definitions.append(Definition{"script_entry_mode", "TEXT", "scriptEntryMode"});
        definitions.append(Definition{"original_file_path", "TEXT", "originalFilePath"});
        definitions.append(Definition{"script_slug", "TEXT", "scriptSlug"});
        definitions.append(Definition{"marketplace_id", "TEXT", "marketplaceId"});
        definitions.append(Definition{"is_locked", "INTEGER", "isLocked"});
        definitions.append(Definition{"is_public", "INTEGER", "isPublic"});
        definitions.append(Definition{"auto_open_output", "INTEGER", "autoOpenOutput"});
        definitions.append(Definition{"section", "TEXT", "section"});
        definitions.append(Definition{"section_id", "TEXT", "sectionId"});
        definitions.append(Definition{"event_triggers", "TEXT", "eventTriggers"});
        
        return definitions;
    }

signals:
    void idChanged();
    void lastRunTimeChanged();
    void scriptContentChanged();
    void interpreterPathChanged();
    void interpreterVersionChanged();
    void scriptTypeChanged();
    void parametersChanged();
    
    
    void parameterStyleChanged();
    void killTimeoutChanged();
    void launchModeChanged();
    void scriptEntryModeChanged();
    void originalFilePathChanged();
    void scriptSlugChanged();
    void marketplaceIdChanged();
    void isLockedChanged();
    void isPublicChanged();
    void autoOpenOutputChanged();
    void sectionChanged();
    void sectionIdChanged();
    void isRunningChanged();
    void eventTriggersChanged();

};

#endif 
