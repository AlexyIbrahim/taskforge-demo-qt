#include "event_trigger.h"
#include <QUuid>
#include <QJsonArray>

EventTrigger::EventTrigger()
    : m_id(QUuid::createUuid().toString(QUuid::WithoutBraces))
    , m_enabled(true)
{
}

EventTrigger::EventTrigger(const QString& id, const QString& type, const QString& scriptPath)
    : m_id(id)
    , m_type(type)
    , m_scriptPath(scriptPath)
    , m_enabled(true)
{
}

QJsonObject EventTrigger::toJson() const
{
    QJsonObject json;
    json["id"] = m_id;
    json["type"] = m_type;
    json["script_path"] = m_scriptPath;
    json["enabled"] = m_enabled;
    
    
    QJsonObject configJson = QJsonObject::fromVariantMap(m_config);
    json["config"] = configJson;
    
    return json;
}

EventTrigger EventTrigger::fromJson(const QJsonObject& json)
{
    EventTrigger trigger;
    trigger.setId(json["id"].toString());
    trigger.setType(json["type"].toString());
    trigger.setScriptPath(json["script_path"].toString());
    trigger.setEnabled(json["enabled"].toBool(true));
    
    
    QJsonObject configJson = json["config"].toObject();
    trigger.setConfig(configJson.toVariantMap());
    
    return trigger;
}

QString EventTrigger::configToJsonString() const
{
    QJsonObject configJson = QJsonObject::fromVariantMap(m_config);
    QJsonDocument doc(configJson);
    return doc.toJson(QJsonDocument::Compact);
}

void EventTrigger::setConfigFromJsonString(const QString& jsonString)
{
    QJsonDocument doc = QJsonDocument::fromJson(jsonString.toUtf8());
    if (!doc.isNull() && doc.isObject()) {
        m_config = doc.object().toVariantMap();
    }
}

bool EventTrigger::isValid() const
{
    return !m_id.isEmpty() && !m_type.isEmpty() && !m_scriptPath.isEmpty();
}

