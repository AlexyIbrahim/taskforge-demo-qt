#ifndef EVENT_TRIGGER_H
#define EVENT_TRIGGER_H

#include <QString>
#include <QVariantMap>
#include <QJsonObject>
#include <QJsonDocument>

class EventTrigger
{
public:
    EventTrigger();
    EventTrigger(const QString& id, const QString& type, const QString& scriptPath);
    
    
    QString id() const { return m_id; }
    QString type() const { return m_type; }
    QString scriptPath() const { return m_scriptPath; }
    bool enabled() const { return m_enabled; }
    QVariantMap config() const { return m_config; }
    
    
    void setId(const QString& id) { m_id = id; }
    void setType(const QString& type) { m_type = type; }
    void setScriptPath(const QString& scriptPath) { m_scriptPath = scriptPath; }
    void setEnabled(bool enabled) { m_enabled = enabled; }
    void setConfig(const QVariantMap& config) { m_config = config; }
    
    
    QJsonObject toJson() const;
    static EventTrigger fromJson(const QJsonObject& json);
    
    
    QString configToJsonString() const;
    void setConfigFromJsonString(const QString& jsonString);
    
    
    bool isValid() const;
    
private:
    QString m_id;
    QString m_type;  
    QString m_scriptPath;
    bool m_enabled;
    QVariantMap m_config;  
};

#endif 

